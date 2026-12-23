# Out-of-band communication for actively used single-header libraries that use Tatr during development

- STATUS: OPEN
- PRIORITY: 100
- TAGS: spec,scope

I wanna use tatr for [nob.h][1], but this is a library that gets
copy-pasted a lot to other projects. Which means all the
`TASK(<huid>)` cookies get copy-pasted too. What if they get
copy-pasted to a project that also uses tatr and some of the HUIDs
collide? We gotta do something to minimize the probability of that
happening.

I see two solutions so far:

1. Just avoid using the `TASK(HUID)` cookies in the final .h file that
   is shipped to the users. This either requires intentionally
   limiting yourself or having some sort of script that strips them
   off.
2. Have some sort of permanent suffix for HUIDs. In case of nob we may
   have HUIDs that look like `20261223-161355-nob`. Such permanent
   suffix should be configured per project. Which means the
   introduction of `.tatr` file in the roof of the project. Or better
   yet in the `task/` folder itself. This should not interfere with a
   per-user suffix to resolve the collisions between several people
   within the same projet: `20261223-161955-nob-rexim` So these
   suffixes should be stackable. The global suffix should be
   implemented in the scope of TASK(20261221-040426).

[1]: https://github.com/tsoding/nob.h
