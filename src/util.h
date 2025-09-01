/*=============================================================================

  p53-cpufreq
  util.h
  Copyright (c)2025 Kevin Boone, GPL3.0

=============================================================================*/

#pragma once

#include "defs.h"

/**
  read_pseudo_file

  Read a specific pseudo-file into memory. This function is used to read the
metric names from tempNN_label and the temperatures themselves from
tempNN_input.  Both will be short strings, and can be read in a single call to
read(). Returns 0 on success.
*/
extern int read_pseudo_file (const char *filename, char *result, int len);

/**
  write_pseudo_file

  Writes a string to the specified pseudo-file, followed by a newline. Returns
0 on sucess.  
*/
extern int write_pseudo_file (BOOL dry_run, const char *filename, char *s);

