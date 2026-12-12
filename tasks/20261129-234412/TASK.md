# UNREACHABLE on tatr-todo when stdin is empty

- STATUS: CLOSED
- PRIORITY: 100
- TAGS: bug

```console
$ tatr todo src/* < /dev/null
src/huid.c:17: Found a TODO: Test Task 1
#include "huid.h"

// TODO: Test Task 1
bool is_alnum_or_dash(char x)
{
Create a task from it? [y,e,n,q,a,c,?] src/tatr.c:717: UNREACHABLE: user_prompt
/bin/bash: line 1: 18349 Aborted                    tatr todo src/* < /dev/null
```
