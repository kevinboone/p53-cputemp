/*=============================================================================

  p53-cpufreq
  cpufreq.c
  Copyright (c)2025 Kevin Boone, GPL3.0

  NOTE: all frequency values are in kHz

=============================================================================*/

#pragma once

// Gets the number of CPUs for cpufreq purposes, which may not be the real
//   number of cores. In case of error, returns -1
extern int cpufreq_get_cpus (void);

// Gets the maximum scaling frequency, or -1 if it cannot be read
extern int cpufreq_get_max (void);

// Gets the minimum scaling frequency, or -1 if it cannot be read
extern int cpufreq_get_min (void);

// Set first n CPUs to this frequency
extern void cpufreq_set_all (BOOL dry_run, int n, int freq);

// Gets the current, actual scaling frequency, or -1 if it cannot be read
extern int cpufreq_get_current_actual (void);

// Gets the current maximum scaling frequency, or -1 if it cannot be read
extern int cpufreq_get_current_max (void);


