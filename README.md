# p53-cputemp

Version 0.1a

## What is this?

`p53-cputemp` attempts to keep the temperature of all CPU cores below a set
value, by adjusting their CPU frequency scaling limits. It works on the Lenovo P53
and similar laptops; it may work on other systems.

I wrote `p53-cputemp` because, to my surprise, I couldn't find any similar
utility. There are plenty of utilities to set and report CPU frequency scaling
parameters, but I didn't find anything that did this against a specific
temperature limit. There are lots of examples of shell scripts that purport
to do what `p53-cputemp` does, but I'm not sure I trust a script to do the 
math needed to give a reasonably smooth temperature response.

`p53-cputemp` uses the hwmon subsystem to read temperatures, and the `cpufreq` 
subsystem to read and set frequency scaling properties. These should both be
built into modern Linux kernels. `p53-cputemp` needs no external utilities.

`p53-cputemp` can be used alongside `p53-fan`, which adjusts the fan response
curve to provide more or less cooling at particular temperatures. While
`p53-fan` can reduce the CPU temperature by increasing cooling, `p53-cputemp`
tries to prevent the generation of excess heat in the first place, by reducing
CPU frequency.

Note that `p53-cputemp` does something rather different from what the CPU
frequency _governor_ does, and is designed to work alongside it, rather than as
an alternative.  The governor adjusts CPU frequency according to load, within
set limits. It is responsible for the second-to-second control of CPU
frequency. `p53-cputemp` does not control CPU frequency -- it just imposes a
maximum frequency, based on the temperature, which influences how the governor
behaves. `p53-cputemp` should work with any frequency governor but, in fact,
modern Intel CPUs only support the `powersave` and `performance` governors. 

## Important note 

`p53-cputemp` cannot guarantee that the CPU temperature will never exceed the set
limit. By default it only samples the temperature every five seconds, and
temperature can increase considerably in that time if there is a sudden increase
in load. I wrote this utility to keep the CPU temperatures to a healthy average
value, over the life my laptop; I accept that sometimes there will be
extremes of temperature, if there are sudden load changes.

`p53-cputemp` is not an alternative to maintaining a computer's cooling system
in good order. If the cooling system isn't working well, then more throttling
has to be applied, earlier, to maintain the temperature within limits. It makes
no difference, in this case, whether the throttling is being done by
`p53-cputemp` the operating system, or anything else. Throttling might rescue a
poorly-cooled computer from heat damage, but it won't help its performance.
 
## Features

- No configuration needed, beyond setting the temperature limit
- Written in C with no dependencies
- Runtime RAM usage less than 100kB 
- Built-in lock mechanism to prevent accidentally running multiple instances
- Background (default) or foreground operation
- Logging to console or system log

## Building and installation

The usual:

    $ make
    $ sudo make install

You'll likely want to have `p53-cputemp` start at boot time. How to do that depends on
which init system you're using, so I can't really give any more information. 
Since `p53-cputemp` does its own locking, you shouldn't need to have the init system
do anything more than simply running `p53-cputemp`, perhaps with a `--temp` 
argument of your choice at boot, and stopping it using `p53-cputemp --stop` at
shutdown. 

## Running

Just run `p53-cputemp` as `root`. For testing purposes, it has a 'dry run' mode,
which can output what the program would do, if it had permission to do it. This mode
works best with `p53-cputemp` running in the foreground, with debug logging
enabled:

    $ p53-cputemp --dry-run --log-level 3 --foreground --temp 65

Unless you specify otherwise, `p53-cputemp` will run as a background process,
and output any log information to the system log. Its default logging level
is '2' -- warnings and errors. In normal operation, it should produce no
output at all.

Please be aware that `p53-cputemp` will start and run, even in the presence of
serious errors that might stop it working: see the note on this point below.

## Command-line options

**-d, --dry-run**

Don't make any changes to CPU frequency; just report what would be done.

**-f, --foreground**

Don't detach from terminal; log to console.

**-i, --interval**

Set the interval between polls, in seconds. The default value is 5.

**-l, --log-level=N**

Set the logging level from 0 (errors only) to 4 (very verbose).
Level 4 is only available in foreground mode, to avoid overwhelming
the system logger.

**-s, --stop**

Stop an instance that is already running.

**-t, --temp=N**

Sets the desired temperature limit, in the range 40-80 Celsius. The default is 
60 Celsius.


## Algorithm

`p53-cputemp` implements a simple proportional feedback controller. At each
poll, it adjusts the CPU scaling frequency by an amount that is proportional to the
difference between the measured temperature and the desired temperature limit. The greater
the temperature difference, the more the scaling frequency will change. 

Because of this proportionality, an overshoot in temperature will usually be
followed by an undershoot. So, in practice, after a sudden increase in load,
the temperature will converge on the set point over a period of 30 seconds or
so.

The constant of proportionality has been chosen by trial-and-error to give a
reasonable compromise between responsiveness and consistency. Increasing the
responsiveness would appear to be a good thing but, if the feedback is too
responsive, the scaling frequency will fluctuate wildly, rather than gradually
converging on the stable value, even with constant load.  Most likely this
behaviour will be accompanied by oscillation of the fan speed. 

There are more sophisticated feedback algorithms, but so far, this one seems
to work tolerably well.

## Notes

It's worth bearing in mind that `p53-cputemp` sets a desired temperature _limit_,
not a desired temperature. Nothing that the program does will increase the
CPU temperature. So long as the temperature is below the set point, then the CPU scaling
frequency limit will be set to maximum. That doesn't mean that the CPU will run
at full speed: it's for the scaling governor to make decisions of that kind.

`p53-cputemp` creates a lock file `/tmp/p53-cputemp.lck`, to assist in preventing
multiple instances being started accidentally. The lock file should be deleted
automatically when `p53-cputemp` shuts down.

In almost all installations, `p53-cputemp` will need to run as root. However, it has
a 'dry-run' mode that an unprivileged user can use for testing. In
this mode, enabling debug logging allows `p53-cputemp` to report its temperature
readings, and display the changes it would make to the CPU frequency. 

If not run with `--foreground`, you'll see no error messages in the console: all
logging is to the system log. `p53-cputemp` will almost always start, so long as it
can lock the lockfile, even with errors. The fact that the program has started
isn't definitive proof that it's working -- you'll need to check the system log.
With initial testing, it's probably better to run it in the foreground, anyway.

The reason that `p53-cputemp` starts even with errors is that some errors have to
be expected when the program starts at boot time. I've noticed that the various
monitoring subsystems can take some time to initialize, and `p53-cputemp` might
start trying to read kernel metrics before they are available. The program just
assumes that this information will be available on the next poll. 

`p53-cputemp` assumes that all CPU cores have the same maximum and minimum scaling
limits. It also assumes that load is distributed more-or-less evenly between the
cores. It will do no harm if that is not the case but, since p53-cputemp limits
the frequencies of all cores on the basis of the hottest one, it might limit
a cooler core unnecessarily. Of course, it some cores are hot and some cool, most
likely the cool core's are lightly loaded anyway. 

When `p53-cputemp` shuts down, it limits all the CPU cores to minimum scaling frequency.
This is the safe approach: if the process is terminated unexpectedly, it should
request cool running. However, if p53-temp is forcibly killed, or it crashes, it
will not be able to make this change.

The `--query` option makes `p53-cputemp` report the current frequency scaling status.
You probably don't need to be `root`, or use `--dry-run` to do this: the relevant
kernel metrics are usually world-readable. The program reports the current limit on
the CPU scaling frequency, and the actual scaling frequency set by the governor. These
need not be the same: Under light load a power-saving governor won't increase the
scaling frequency even if it is allowed to. You might see the 'actual' scaling
frequency vary widely even when the 'maximum' value is reasonably constant -- this
is the work of the governor. Of course, the maximum value can vary considerably
too, and that _is_ the work of `p53-cpufreq`.

The choice of scaling governor doesn't really affect maximum CPU temperature, and 
`p53-cputemp` should work with any governor, and set the same temperature.
The real difference in governors is how quickly the CPU frequency responds to
load. With the `powersave` governor, a spike in load of less than a few seconds
might not increase the CPU frequency much, where it would increase immediately
with the `performance` governor. With sustained load, however, the choice of
governor makes little difference to CPU frequency or temperature.

In case it's not obvious: it will be easier to maintain a given temperature
with less throttling if the cooling fan is running faster. Using `p53-fan`
or some other fan-control utility allows the fan to blow harder at lower
temperatures than the default, allowing for better performance at a specific
temperature.

There might be some value in experimenting with the poll interval (`--interval`).
There's no value in making it too small, because a computer's cooling system has
a certain amount of heat capacity -- temperature changes just don't happen
all that quickly. In addition, the more frequently `p53-cputemp` polls, the more
likely it is to create load of its own. However, an interval of two or three
seconds seems to work better on some systems that the default five seconds.

It is important to understand that `p53-cputemp` only controls CPU frequency limits, and
nothing else. In particular, it will not influence the behaviour or a discrete GPU,
if fitted. In practice, reducing the CPU frequency will often have the side-effect
of taking load off the GPU, but there are certain applications that use the GPU
for processing, where that isn't the case. So far as I know, there is no more-or-less
universal way to control the frequency of a GPU.

## Legal

`p53-cputemp` is copyright (c)2025 Kevin Boone, released under the terms of the
GNU Public Licence, v3.0. There is no warranty of any kind.

## Release history

0.1a, August 2025  
First release.



