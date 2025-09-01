/*=============================================================================

  p53-cpufreq
  util.c
  Copyright (c)2025 Kevin Boone, GPL3.0

=============================================================================*/

#include <stdio.h>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include "defs.h" 
#include "config.h" 
#include "mylog.h" 
#include "util.h" 

/**
  read_pseudo_file
*/
int read_pseudo_file (const char *filename, char *result, int len)
  {
  mylog_trace ("Reading pseudofile '%s'", filename);
  int f = open (filename, O_RDONLY);
  if (f >= 0)
    {
    int n = read (f, result, len);
    close (f);
    if (n > 0)
      {
      result[n] = 0;
      int l = strlen (result);
      if (result[l - 1] == 10)
        result[l - 1] = 0;
      return 0;
      }
    else
      {
      mylog_trace ("'%s' could be opened, but error on reading", filename);
      return -1; 
      }
    }
  mylog_trace ("Can' open '%s' for reading", filename);
  return -1; 
  }

/**
  write_pseudo_file
*/
int write_pseudo_file (BOOL dry_run, const char *filename, char *text)
  {
  mylog_trace ("Writing '%s' to pseudo-file '%s'", text, filename);
  if (dry_run)
    {
    return 0;
    }
  int ret = -1;
  int f = open (filename, O_WRONLY);
  if (f >= 0)
    {
    int n = write (f, text, strlen (text));
    mylog_trace ("write() returned %d", n);
    close (f);
    ret = 0;
    }
  else
    {
    ret = -1;
    mylog_error ("Can't open '%s' for writing", filename);
    }
  return ret;
  }




