#pragma once

#include "music/piece.hpp"

#include <expected>
#include <string>
#include <string_view>

// The major key with this many sharps (positive) or flats (negative).
KeySignature keySignatureForFifths(int fifths);

// Reads the first staff of the first part of an uncompressed MusicXML score
// (score-partwise), which is taken to be written for guitar. Notes of all
// voices that start together form one step. Rests, grace notes and the
// continuations of ties are left out; repeats are not played twice; only the
// first key signature is used.
//
// Guitar music is written an octave above where it sounds. Files say so in
// different ways, or not at all, so the octave is taken from the transposition
// or the clef if there is one, and corrected if more notes fit on the guitar
// in another octave. A few notes that still do not fit are left out, as
// scanned scores have misread notes.
//
// Returns a message for the player if the file cannot be used.
std::expected<Piece, std::string> readMusicXml(std::string_view text);
