#pragma once

/// chess.hpp debug macros - uncomment to enable

// Write extra information to stdout after every move
//#define MOVE_CHECK_LOG

// Write castling rights flags to stdout
//#define CASTLING_LOG

// If the above option is enabled throws on every failed assert as opposed to
// simply outputting a warning
#define THROW_ON_FAILED_ASSERTS

// Enables logging entire move history, may affect memory usage and performance
//#define MOVE_HISTORY

/// algortihm.cpp debug macros - uncomment to enable

// Enables integrity checks inside the AI
//#define DEBUG_MODE

// Enables to read algorithm characteristics
//#define OPTIMIZATION_MODE