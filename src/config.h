/*=============================================================================

  p53-fan
  config.h
  Copyright (c)2025 Kevin Boone, GPL3.0

=============================================================================*/

#pragma once

#define HWMON_ROOT "/sys/class/hwmon"
#define LOCK_FILE "/tmp/p53-cputemp.lck"
#define CPUS_PRESENT_FILE "/sys/devices/system/cpu/online"
#define CPUFREQ_BASE "/sys/devices/system/cpu/"
#define MIN_FREQ_FILE CPUFREQ_BASE "/cpu0/cpufreq/cpuinfo_min_freq"
#define MAX_FREQ_FILE CPUFREQ_BASE "cpu0/cpufreq/cpuinfo_max_freq"
#define CUR_FREQ_FILE CPUFREQ_BASE "/cpu0/cpufreq/scaling_cur_freq"
#define CUR_MAX_FREQ_FILE CPUFREQ_BASE "/cpu0/cpufreq/scaling_max_freq"

