#include "process.hpp"

#include <atomic>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <csignal>
#include <cstdio>
#include <sys/wait.h>
#include <unistd.h>
#endif

#ifdef _WIN32

namespace
{

std::wstring widen(const std::string& text)
{
   const int length = MultiByteToWideChar(
      CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
   std::wstring out(static_cast<std::size_t>(length), L'\0');
   MultiByteToWideChar(
      CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), length);
   return out;
}

// Quotes an argument as the C runtime of the started program splits them.
std::wstring quoted(const std::wstring& argument)
{
   std::wstring out = L"\"";
   std::size_t backslashes = 0;
   for (const wchar_t c : argument)
   {
      if (c == L'\\')
      {
         ++backslashes;
      }
      else
      {
         if (c == L'"')
         {
            out.append(backslashes + 1, L'\\'); // doubles them and escapes the quote
         }
         backslashes = 0;
      }
      out += c;
   }
   out.append(backslashes, L'\\');
   out += L'"';
   return out;
}

} // namespace

struct Process::State
{
   HANDLE process{nullptr};
   HANDLE job{nullptr}; // ends the programs it started as well
   HANDLE output{nullptr};
   std::string pending;
};

Process::Process(const std::vector<std::string>& arguments)
   : m_state{std::make_unique<State>()}
{
   std::wstring command;
   for (const std::string& argument : arguments)
   {
      command += (command.empty() ? L"" : L" ") + quoted(widen(argument));
   }

   SECURITY_ATTRIBUTES inheritable{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
   HANDLE read_end = nullptr;
   HANDLE write_end = nullptr;
   if (CreatePipe(&read_end, &write_end, &inheritable, 0) == 0)
   {
      return;
   }
   SetHandleInformation(read_end, HANDLE_FLAG_INHERIT, 0);

   STARTUPINFOW startup{};
   startup.cb = sizeof(startup);
   startup.dwFlags = STARTF_USESTDHANDLES;
   startup.hStdOutput = write_end;
   startup.hStdError = write_end;
   PROCESS_INFORMATION started{};
   const BOOL ok = CreateProcessW(
      nullptr, command.data(), nullptr, nullptr, TRUE,
      CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr, nullptr, &startup, &started);
   CloseHandle(write_end);
   if (ok == 0)
   {
      CloseHandle(read_end);
      return;
   }

   m_state->job = CreateJobObjectW(nullptr, nullptr);
   if (m_state->job != nullptr)
   {
      JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
      limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
      SetInformationJobObject(
         m_state->job, JobObjectExtendedLimitInformation, &limits, sizeof(limits));
      AssignProcessToJobObject(m_state->job, started.hProcess);
   }
   ResumeThread(started.hThread);
   CloseHandle(started.hThread);
   m_state->process = started.hProcess;
   m_state->output = read_end;
}

Process::~Process()
{
   terminate();
   if (m_state->output != nullptr)
   {
      CloseHandle(m_state->output);
   }
   if (m_state->process != nullptr)
   {
      CloseHandle(m_state->process);
   }
   if (m_state->job != nullptr)
   {
      CloseHandle(m_state->job);
   }
}

bool Process::readLine(std::string& line)
{
   while (true)
   {
      const std::size_t end = m_state->pending.find('\n');
      if (end != std::string::npos)
      {
         line = m_state->pending.substr(0, end);
         m_state->pending.erase(0, end + 1);
         if (line.ends_with('\r'))
         {
            line.pop_back();
         }
         return true;
      }
      char buffer[4096];
      DWORD count = 0;
      if (m_state->output == nullptr
          or ReadFile(m_state->output, buffer, sizeof(buffer), &count, nullptr) == 0
          or count == 0)
      {
         line = std::exchange(m_state->pending, {});
         return not line.empty();
      }
      m_state->pending.append(buffer, count);
   }
}

int Process::wait()
{
   if (m_state->process == nullptr)
   {
      return -1;
   }
   WaitForSingleObject(m_state->process, INFINITE);
   DWORD code = 0;
   return GetExitCodeProcess(m_state->process, &code) != 0 ? static_cast<int>(code) : -1;
}

void Process::terminate()
{
   if (m_state->job != nullptr)
   {
      TerminateJobObject(m_state->job, 1);
   }
   else if (m_state->process != nullptr)
   {
      TerminateProcess(m_state->process, 1);
   }
}

#else

struct Process::State
{
   std::atomic<pid_t> pid{-1}; // also its process group
   FILE* output{nullptr};
};

Process::Process(const std::vector<std::string>& arguments)
   : m_state{std::make_unique<State>()}
{
   std::vector<char*> argv;
   for (const std::string& argument : arguments)
   {
      argv.push_back(const_cast<char*>(argument.c_str()));
   }
   argv.push_back(nullptr);

   int ends[2];
   if (arguments.empty() or pipe(ends) != 0)
   {
      return;
   }
   const pid_t pid = fork();
   if (pid == 0)
   {
      // Its own group, so that the programs it starts can be stopped with it.
      setpgid(0, 0);
      dup2(ends[1], STDOUT_FILENO);
      dup2(ends[1], STDERR_FILENO);
      close(ends[0]);
      close(ends[1]);
      execvp(argv.front(), argv.data());
      _exit(127);
   }
   close(ends[1]);
   if (pid < 0)
   {
      close(ends[0]);
      return;
   }
   setpgid(pid, pid); // in case the child has not done it yet
   m_state->pid = pid;
   m_state->output = fdopen(ends[0], "r");
}

Process::~Process()
{
   terminate();
   if (m_state->output != nullptr)
   {
      fclose(m_state->output);
   }
   const pid_t pid = m_state->pid.exchange(-1);
   if (pid > 0)
   {
      waitpid(pid, nullptr, 0);
   }
}

bool Process::readLine(std::string& line)
{
   line.clear();
   if (m_state->output == nullptr)
   {
      return false;
   }
   for (int c = std::fgetc(m_state->output); c != EOF; c = std::fgetc(m_state->output))
   {
      if (c == '\n')
      {
         return true;
      }
      line += static_cast<char>(c);
   }
   return not line.empty();
}

int Process::wait()
{
   const pid_t pid = m_state->pid.exchange(-1);
   int status = 0;
   if (pid <= 0 or waitpid(pid, &status, 0) != pid or not WIFEXITED(status))
   {
      return -1;
   }
   return WEXITSTATUS(status);
}

void Process::terminate()
{
   const pid_t pid = m_state->pid.load();
   if (pid > 0)
   {
      kill(-pid, SIGTERM);
   }
}

#endif
