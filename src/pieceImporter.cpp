#include "pieceImporter.hpp"

#include "platform/appPaths.hpp"

#include <filesystem>
#include <string_view>
#include <utility>
#include <vector>

namespace
{

#ifdef _WIN32
constexpr const char* PYTHON = "python";
#else
constexpr const char* PYTHON = "python3";
#endif
constexpr std::string_view SCRIPT = "scan_to_piece.py";

// What the script prints.
constexpr std::string_view WROTE = "Wrote ";
constexpr std::string_view FAILED = "scan_to_piece: ";
constexpr int CANCELLED = 2;
constexpr int NOT_FOUND = 127;

} // namespace

PieceImporter::~PieceImporter()
{
   {
      const std::scoped_lock lock{m_mutex};
      if (m_process != nullptr)
      {
         m_process->terminate();
      }
   }
   if (m_thread.joinable())
   {
      m_thread.join();
   }
}

void PieceImporter::start()
{
   {
      const std::scoped_lock lock{m_mutex};
      if (m_progress.has_value())
      {
         return;
      }
      m_progress = "Starting the import ...";
      m_result.reset();
   }
   if (m_thread.joinable())
   {
      m_thread.join(); // the previous import has ended
   }
   m_thread = std::thread{[this] { run(); }};
}

std::optional<std::string> PieceImporter::progress() const
{
   const std::scoped_lock lock{m_mutex};
   return m_progress;
}

std::optional<PieceImporter::Result> PieceImporter::takeResult()
{
   const std::scoped_lock lock{m_mutex};
   return std::exchange(m_result, std::nullopt);
}

void PieceImporter::run()
{
   const auto process = std::make_shared<Process>(std::vector<std::string>{
      PYTHON,
      "-u", // so that its progress arrives line by line
      appFile(SCRIPT).string(),
      "--choose",
      "--setup-if-missing",
      "--unique",
   });
   {
      const std::scoped_lock lock{m_mutex};
      m_process = process;
   }

   Result result;
   std::string line;
   while (process->readLine(line))
   {
      if (line.starts_with(WROTE))
      {
         result.file = std::filesystem::path{line.substr(WROTE.size())}.filename().string();
      }
      else if (line.starts_with(FAILED))
      {
         if (result.message.empty())
         {
            result.message = line.substr(FAILED.size());
         }
      }
      else if (not line.empty())
      {
         const std::scoped_lock lock{m_mutex};
         m_progress = line;
      }
   }

   const int code = process->wait();
   if (code == NOT_FOUND or code == -1)
   {
      result.message = "Importing needs Python 3, which could not be started.";
   }
   else if (code != 0 and code != CANCELLED and result.message.empty())
   {
      result.message = "The import failed.";
   }

   const std::scoped_lock lock{m_mutex};
   m_process.reset();
   m_progress.reset();
   m_result = std::move(result);
}
