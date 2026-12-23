#pragma once

#include <memory>
#include <string>
#include <vector>

// Another program that runs alongside this one, with its output (standard
// output and errors together) read line by line.
class Process
{
public:
   // Starts the program, which is looked up in the PATH. Arguments are UTF-8.
   explicit Process(const std::vector<std::string>& arguments);
   // Stops the program if it still runs.
   ~Process();
   Process(const Process&) = delete;
   Process& operator=(const Process&) = delete;

   // Waits for the next line of output. Returns false once there is no more,
   // which is also the case if the program could not be started.
   bool readLine(std::string& line);
   // Waits for the program to end and returns its exit code, or -1 if it did
   // not start or did not exit normally. Call this once.
   int wait();
   // Stops the program and the programs it started. May be called from
   // another thread while one reads or waits.
   void terminate();

private:
   struct State;
   std::unique_ptr<State> m_state;
};
