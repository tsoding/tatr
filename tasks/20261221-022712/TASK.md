# Some sort of `tatr-envar` tool that enables you to explore existing envars

- STATUS: CLOSED
- PRIORITY: 100
- TAGS: wontfix

There is a little bit of a problem with `TATR_EDITOR` because there is also `EDITOR`.
Is `EDITOR` a separate variable or are they connected? They basically **configure** the
same parameter. And in the future this parameter will be also supplied from a configuration
file. See TASK(20261221-040426).

So I do not think that this should be framed as a command that explores environemnt variables
only. This should be a command that explores the configuration in general! Something like
`tatr-config`. Which is super close to how git does that as well.

tatr new  'Some sort of `tatr-envar` tool that enables you to explore existing envars'
