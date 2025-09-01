/*=============================================================================

  p53-fan
  hwmon_scan.c
  Copyright (c)2025 Kevin Boone, GPL3.0

=============================================================================*/

#include <stdio.h>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <limits.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "defs.h" 
#include "config.h" 
#include "mylog.h" 
#include "util.h" 
#include "hwmon_scan.h" 

/**
  should_include

  Decide what metrics to include in the calculation of maximum temperature.
  This function takes the driver name and the label -- that is, the
  contents of the file inputNN_label that is alongside inputNN_temp. Not all
  hwmon drivers use labels.

  This method returns TRUE if the metric should be included. At present, we
  include everything from the 'coretemp' driver, which amounts to all the CPU
  cores and the package temperature. The Linux kernel exposes additional CPU
  temperature metrics for some models, but these don't seem to differ much from
  what coretemp says. 
*/
static BOOL should_include (const char *driver, const char *label, 
         const HSContext *context)
  {
  // Include all the CPU cores
  if (strncmp (driver, "coretemp", 8) == 0) return TRUE; 
  return FALSE;
  }

/**
  do_file 

  This function is called for every file under /sys/class/hwmon. It ignores
files that don't match 'temp*_input' -- these are the temperature metrics.
For each matching file it reads tempNN_label to get the sensor name, then
calls should_include() to determine whether this is a sensor whose temperature
should be included. If it is, we use it to work out the maximum temperature
for the current poll.
*/
static void do_file (const char *driver, const char *path, HSContext *context)
  {
  if (strstr (path, "/temp"))
    {
    if (strstr (path, "_input"))
      {
      char label_file[PATH_MAX];
      strcpy (label_file, path);
      char *p = strrchr (label_file, '_');
      if (p)
        {
        strcpy (p, "_label");
        //printf ("file=%s\n", path);
        char label[32];
        label[0] = 0;
        //printf ("label=%s\n", label_file);
        char *current_label;
        if (read_pseudo_file (label_file, label, sizeof (label)) == 0)
          current_label = label; 
        else
          {
          current_label = "?";
          mylog_trace ("Label file '%s' does not exist", label_file);
          }
        // The absence of a label file does not stop us including the
        //temperature
        if (should_include (driver, label, context))
          {
          context->valid = TRUE; // Indicate that we got at least one 
                                 //   matching sensor in this poll
	  char temp_string[30];
	  if (read_pseudo_file (path, temp_string, sizeof (temp_string)) == 0)
	    {
	    // Got a temperature
	    int temp = atoi (temp_string) / 1000;
	    mylog_debug ("Sensor '%s:%s:(%s)' has temperature %d", 
	      driver, current_label, path, temp);
	    if (temp > context->temp)
	      {
	      context->temp = temp;
	      }
	    }
          }
        }
      }
    }
  }

/**
  do_dir
  
  Enumerate a directory under /sys/class/hwmon. Be aware that these
directories are likely to be symlinks, so we can't use the d_type field in
struct dirent to distinguish files from directories: we need to call stat()
explicitly.

  So far as I know, there's never a need to descend more than one level of the
directory tree, to find all the tempNN_input files. In fact, trying to do so
will fail horribly, as there are circular links in the tree.  

  do_dir won't fail if a directory can't be opened, unless it's the very
top-level directory /sys/class/hwmon. It just assumes that the absent
directory corresponds to some driver that hasn't yet initialized fully. But if
/sys/class/hwmon itself is absent, something is very wrong.
*/
static int do_dir (int level, const char *full_path, HSContext *context)
  {
  int ret = 0;
  char name[32];
  char name_file[PATH_MAX];

  const char *current_name;
  strcpy (name_file, full_path);
  strcat (name_file, "/name");
  if (read_pseudo_file (name_file, name, sizeof (name)) == 0)
    current_name = name;
  else
    current_name = "?";

  DIR *d = opendir (full_path);
  if (d)
    {
    struct dirent *de = readdir (d);
    while (de)
      {
      if (de->d_name[0] != '.') 
        {
	char new_path[PATH_MAX];
	strcpy (new_path, full_path);
	strcat (new_path, "/"); 
	strcat (new_path, de->d_name); 
        struct stat sb;
        if (stat (new_path, &sb) == 0)
          {
          if (S_ISDIR (sb.st_mode)) 
            {
	    mylog_trace ("Expanding directory '%s'", new_path);
            if (level < 1) do_dir (level + 1, new_path, context);
            }
          else
            {
            do_file (current_name, new_path, context);
            }
          }
        else
          mylog_warn ("Can't stat directory '%s': %s", full_path, strerror (errno));
        }
      de = readdir (d);
      }
    closedir (d);
    }
  else
    {
    mylog_warn ("Can't open  directory '%s': %s", full_path, strerror (errno));
    // If this is the top-level directory, /sys/class/hwmon, then failing to
    //   open it must be a fatal error
    if (level == 0) ret = -1;
    }
  return ret;
  }

/**
  hwmon_scan 

  Scan the entire hwmon tree, reading temperatures that match our criteria.
The results are stored in context, which also supplies settings that restrict
the search. This method returns zero if it succeeds, which it almost certainly
will. The only reason for it to fail is if /sys/class/hwmon does not exist, or
it can't find even one valid temperature sensor thereunder.
*/
int hwmon_scan (HSContext *context)
  {
  context->temp = -273; // Absolute zero :)
  context->valid = FALSE;
  if (do_dir (0, HWMON_ROOT, context) != 0) return -1;
  if (context->valid) return 0;
  mylog_warn ("No valid, matching sensors detected");
  return -1;
  }


