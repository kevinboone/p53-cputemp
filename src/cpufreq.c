/*=============================================================================

  p53-cputemp
  cpufreq.c
  Copyright (c)2025 Kevin Boone, GPL3.0

=============================================================================*/

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include "defs.h" 
#include "config.h" 
#include "mylog.h" 
#include "util.h" 
#include "cpufreq.h" 


/**
  cpufreq_get_cpus
*/
int cpufreq_get_cpus (void)
  {
  mylog_trace ("Trying to get cpufreq CPU count");
  char s[32];
  int ret = read_pseudo_file (CPUS_PRESENT_FILE, s, sizeof (s));
  if (ret == 0)
    {
    mylog_trace ("present file reads '%s'", s);
    char *p;
    if ((p = strchr (s, '-')))
      {
      int c = atoi (p + 1) + 1;
      mylog_trace ("present file shows %d CPUs", c); 
      return c;
      }
    else
      mylog_trace ("cpufreq present file in odd format '%s'", s);
    }
  return -1;
  }

/**
  cpufreq_get_max 
*/
int cpufreq_get_max (void)
  {
  mylog_trace ("Trying to get max scaling freq");
  char s[32];
  int ret = read_pseudo_file (MAX_FREQ_FILE, s, sizeof (s));
  if (ret == 0)
    {
    mylog_trace ("max freq file reads '%s'", s);
    return atoi (s);
    }
  return -1;
  }

/**
  cpufreq_get_min
*/
int cpufreq_get_min (void)
  {
  mylog_trace ("Trying to get min scaling freq");
  char s[32];
  int ret = read_pseudo_file (MIN_FREQ_FILE, s, sizeof (s));
  if (ret == 0)
    {
    mylog_trace ("max freq file reads '%s'", s);
    return atoi (s);
    }
  return -1;
  }


/**
  cpufreq_set_all
*/
void cpufreq_set_all (BOOL dry_run, int n, int freq)
  {
  for (int i = 0; i < n; i++)
    {
    mylog_trace ("Setting CPU %d to freq %d", i, freq);
    char freq_file [64];
    char s[32];
    snprintf (freq_file, sizeof (freq_file), CPUFREQ_BASE "cpu%d/cpufreq/scaling_max_freq", i);
    mylog_trace ("CPU %d pseudo-file is '%s'", i, freq_file); 
    snprintf (s, sizeof (s), "%d", freq);
    write_pseudo_file (dry_run, freq_file, s);
    }
  }

/**
  cpufreq_get_current
*/
int cpufreq_get_current_actual (void)
  {
  char s[32];
  int ret = read_pseudo_file (CUR_FREQ_FILE, s, sizeof (s));
  if (ret == 0)
    {
    return atoi (s) / 1000;
    }
  return -1;
  }

/**
  cpufreq_get_current_max
*/
int cpufreq_get_current_max (void)
  {
  char s[32];
  int ret = read_pseudo_file (CUR_MAX_FREQ_FILE, s, sizeof (s));
  if (ret == 0)
    {
    return atoi (s) / 1000;
    }
  return -1;
  }


