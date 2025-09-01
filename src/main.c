/*=============================================================================

  p53-cputemp
  main.c
  Copyright (c)2025 Kevin Boone, GPL3.0

=============================================================================*/

#include <stdio.h>
#include <unistd.h>
#include <signal.h>
#include <stdlib.h>
#include <getopt.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/file.h>
#include "config.h"
#include "defs.h"
#include "hwmon_scan.h"
#include "cpufreq.h"
#include "mylog.h"

// dry_run is set by a command-line switch. It has to be global, because it's
// used in the tidy-up signal handler.
BOOL dry_run = FALSE;

// We also have to make the lock FS global, for the same reason. The program
// will hold a lock on this file so long as it is running.
int lock_fd = -1;

int min_freq = -1;
int max_freq = -1;
int cpus = -1;

/** 
  get_lock

  Create a lock on the lockfile. Return 0 if the file can be locked.  If it
can't be locked, then most likely another instance is already running.
*/
static int get_lock (void)
  {
  if ((lock_fd = open (LOCK_FILE, O_WRONLY|O_CREAT, 0666)) == -1)
    return -1;

  if (flock (lock_fd, LOCK_EX | LOCK_NB) == 0)
    {
    // Write our PID to the lock file
    int pid = getpid();
    char s[50];
    sprintf (s, "%d\n", pid);
    write (lock_fd, s, strlen(s));
    return 0; 
    }
  else
    return -1; 

  return 0;
  }

/** 
  remove_lock

  Close the lock file, releasing the lock, then delete the file. We only do
this at shut-down.
*/
static void remove_lock (void)
  {
  if (lock_fd != -1) close (lock_fd);
  lock_fd = -1;
  unlink (LOCK_FILE);
  }

/**
  signal_quit

  All the quit/stop/terminate signals end up here. We set the CPU frequency
  to minimum (if we know what that is) for safety. 
*/
static void signal_quit (int dummy)
  {
  mylog_info ("Caught signal: cleaning up");
  if (min_freq > 1)
    {
    mylog_info ("Setting CPU freq to minimum %d kHz", min_freq);
    cpufreq_set_all (dry_run, cpus, min_freq);
    }
  remove_lock();
  exit (0);
  }

/**
  main_loop 

  This is where all the work gets done: Just keep scanning the temperature and
adjusting the scaling frequency, until the program receive a signal.
*/
static void main_loop (int interval, int temp_set_point)
  {
  int cur_freq = -1;
  HSContext hs_context;
  while (1)
    {
    if (hwmon_scan (&hs_context) == 0)
      {
      mylog_info ("Temp %dC", hs_context.temp);
      if (cpus <= 1) 
        {
        cpus = cpufreq_get_cpus();
        mylog_debug ("cpufreq reports %d CPUs", cpus);
        }

      if (cpus > 1) 
        {
        if (min_freq <= 1) 
          {
          min_freq = cpufreq_get_min ();
          mylog_debug ("cpufreq reports min freq %d", min_freq); 
          }
        if (max_freq <= 1) 
          {
          max_freq = cpufreq_get_max ();
          mylog_debug ("cpufreq reports max freq %d", max_freq); 
          cur_freq = max_freq;
          cpufreq_set_all (dry_run, cpus, cur_freq);
          }
        if (max_freq > 1 && min_freq > 1 && cur_freq)
          {
          mylog_debug ("last set frequency was %d", cur_freq); 

          int diff = temp_set_point - hs_context.temp;
          mylog_debug ("Temperature difference is  %dC", diff); 

          int K = 100000; 
          cur_freq = K * diff +  cur_freq; 
          if (cur_freq > max_freq) cur_freq = max_freq;
          if (cur_freq < min_freq) cur_freq = min_freq;
          
          mylog_debug ("New frequency is %d kHz", cur_freq); 
          cpufreq_set_all (dry_run, cpus, cur_freq);
          }
        else
          mylog_warn ("Can't read max and min scaling frequencies");
        }
      else
        {
        mylog_warn ("Couldn't get cpufreq CPU count");
        }
      }
    else
      {
      mylog_warn ("Couldn't read CPU temperatures");
      }
    sleep(interval);
    }
  }


/**
  do_stop

  Try to stop an existing instance of the program.
*/
static void do_stop (void)
  {
  int f = open (LOCK_FILE, O_RDONLY);
  if (f >= 0)
    {
    char line[32];
    int n = read (f, line, sizeof (line));
    if (n > 1 && n < sizeof (line))
      {
      line[n] = 0;
      if (line[n - 1] == 10) line[n - 1] = 0; 
      int pid = atoi (line);
      if (pid > 0)
        {
        if (kill (pid, SIGTERM) != 0)
          mylog_error ("Can't send signal: %s", strerror (errno));
        }
      }
    else
      mylog_error ("Can't read lock file '%s'", LOCK_FILE);
    close (f);
    }
  else
    mylog_error ("Can't open lock file '%s': is program running?", LOCK_FILE);
  }

/**
  do_query
*/
static void do_query (void)
  {
  if (access (LOCK_FILE, R_OK) == 0)
    printf (APPNAME " appears to be running\n"); 
  else
    printf (APPNAME " appears not to be running\n"); 

  int max_freq = cpufreq_get_current_max();
  if (max_freq >= 1)
    printf ("Current maximum CPU scaling frequency is %d MHz\n", max_freq); 
  else
    printf ("Current maximum CPU scaling frequency is unknown\n"); 

  int curr_freq = cpufreq_get_current_actual();
  if (curr_freq >= 1)
    printf ("Current actual CPU scaling frequency is %d MHz\n", curr_freq); 
  else
    printf ("Current actual CPU scaling frequency is unknown\n"); 

  HSContext hs_context;
  if (hwmon_scan (&hs_context) == 0)
    printf ("Hottest core temperature is %dC\n", hs_context.temp);
  else
    printf ("Hottest core temperature is unknown\n");
  }

/**
  main
*/
int main (int argc, char **argv)
  {
  // Command-line switches
  BOOL show_version = FALSE;
  BOOL show_help = FALSE;
  BOOL foreground = FALSE;
  BOOL stop = FALSE;
  BOOL query = FALSE;
  int interval = -1;
  int log_level = MYLOG_WARN;
  int set_temp = 60;

  static struct option long_options[] =
    {
     {"dry-run", no_argument, NULL, 'd'},
     {"foreground", no_argument, NULL, 'f'},
     {"help", no_argument, NULL, 'h'},
     {"interval", required_argument, NULL, 'i'},
     {"log-level", required_argument, NULL, 'l'},
     {"query", no_argument, NULL, 'q'},
     {"stop", no_argument, NULL, 's'},
     {"temp", required_argument, NULL, 't'},
     {"version", no_argument, NULL, 'v'},
     {0, 0, 0, 0}
    };

  int opt;
  while (1)
    {
    int option_index = 0;
    opt = getopt_long (argc, argv, "dfhqsvi:l:t:",
      long_options, &option_index);

    if (opt == -1) break;

    switch (opt)
      {
      case 'd': dry_run = TRUE; break;
      case 'f': foreground = TRUE; break;
      case 'h': show_help = TRUE; break;
      case 'i': interval = atoi (optarg); break;
      case 'l': log_level = atoi (optarg); break;
      case 't': set_temp = atoi (optarg); break;
      case 'q': query = TRUE; break;
      case 's': stop = TRUE; break;
      case 'v': show_version = TRUE; break;
      case '?': exit(0); // Bad argument
      }
    }

  if (stop)
    {
    do_stop();
    exit (0);
    }

  if (show_version)
    {
    printf (APPNAME " version " VERSION "\n");
    printf ("Copyright (c)2025 Kevin Boone\n");
    printf ("Distributed under the terms of the GNU Public Licence, v3.0\n");
    exit (0);
    }

  if (show_help)
    {
    printf ("Usage: " APPNAME " [-cdfhilsv]\n");
    printf ("  -d, --dry-run       don't change anything\n");
    printf ("  -f, --foreground    run in foreground, and log to console\n");
    printf ("  -h, --help          show this message\n");
    printf ("  -i, --interval=N    scan interval seconds (5)\n");
    printf ("  -l, --log-level=N   log verbosity 0-4 (2)\n");
    printf ("  -q, --query         get the current status\n");
    printf ("  -s, --stop          stop a running instance\n");
    printf ("  -t, --temp=N        set temperature (60)\n");
    printf ("  -v, --version       show version\n");
    exit (0);
    }

  if (query)
    {
    do_query();
    exit (0);
    }

  if (set_temp < 40 || set_temp > 80)
    {
    mylog_error (APPNAME ": set temperature must be in the range 40-80 Celsius");
    exit (0);
    }

  mylog_level = log_level;

  if (get_lock() == 0)
    {
    if (1) // TODO
      {
      signal (SIGINT, signal_quit);
      signal (SIGQUIT, signal_quit);
      signal (SIGTERM, signal_quit);

      if (!foreground)
	{
	mylog_syslog = TRUE;
	remove_lock();
	daemon (0, 0);
	get_lock();
	}
    
      mylog_info ("Starting with target maximum temperature %dC", set_temp);

      if (interval <= 0) interval = 5;

      main_loop (interval, set_temp);

      // We don't normally get here
      mylog_info ("Finished");
      }
    remove_lock();
    }
  else
    {
    mylog_error ("Can't lock %s: is another instance running?", LOCK_FILE);
    }

  exit (0);
  } 


