#ifndef TIMESTAMP_HPP
#define TIMESTAMP_HPP
// This file is meant to be reloaded on every build
// Cmake will `touch` this before actual buildind starts

#define COMPILE_TIMESTAMP __DATE__ " " __TIME__

#endif // TIMESTAMP_HPP
