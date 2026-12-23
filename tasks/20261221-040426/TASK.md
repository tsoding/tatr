# Introduce configuration file

- STATUS: OPEN
- PRIORITY: 100
- TAGS: scope

Extracted from TASK(20260901-051338).

Some sort of a config file in home folder. It must be per user, not per repo.

Things to add to the config file:
- [ ] `TATR_EDITOR` envar
- [ ] `TATR_EDITOR_THRESHOLD` envar
- [ ] `TATR_GREP` envar
- [ ] Default suffix (the default value for the `-s` flag of `tatr-new` and others).
      The could also have an envar btw.

---

Consider implementing `tatr-config` in the scope of this task too. See TASK(20261221-022712).
