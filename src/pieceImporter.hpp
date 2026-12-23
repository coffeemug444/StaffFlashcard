#pragma once

#include "platform/process.hpp"

#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

// Turns scanned sheet music into a piece in the background, by running
// scan_to_piece.py: it asks for the files, recognises the notes and writes the
// piece into the pieces folder.
class PieceImporter
{
public:
   struct Result
   {
      std::string file; // the name of the new piece's file; empty if there is none
      std::string message; // what went wrong; empty if nothing did
   };

   PieceImporter() = default;
   // Stops an import that still runs.
   ~PieceImporter();
   PieceImporter(const PieceImporter&) = delete;
   PieceImporter& operator=(const PieceImporter&) = delete;

   // Does nothing while an import runs.
   void start();
   // What the import is doing; nullopt if none runs.
   std::optional<std::string> progress() const;
   // The outcome of an import that has ended, once.
   std::optional<Result> takeResult();

private:
   void run();

   mutable std::mutex m_mutex; // guards everything below but the thread
   std::shared_ptr<Process> m_process;
   std::optional<std::string> m_progress;
   std::optional<Result> m_result;
   std::thread m_thread;
};
