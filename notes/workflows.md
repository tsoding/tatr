# Workflows

Some useful workflows I discovered while using tatr. They are not in
any way mandatory to follow. This is just what I discovered works for
me personally. I encourage everybody to be creative and come up with
your own workflows that work for you.

This document will be changing over time as I discover more workflows
and/or refine the existing ones.

## Scope

As the amount of open tasks grows it becomes difficult to focus on all
of them at once. What I do is I usually introduce a tag `scope` and
keep the tasks I'm currently focusing on under it. I can always view
them with

```console
$ tatr ls :scope
```

When the scope grows too big I start knocking tasks out from it
without closing them (a.k.a. putting them to backlog)

## Backlog Refinement

As the backlog grows (the backlog is everything that is not in the
[scope](#scope)) it's important to periodically go through it and make
sure that all the tasks are still relevant.

What I do first is I mark all the tasks with a tag `refine`:

```console
$ tatr ls -update +refine any
```

Then I list all the tasks with the tag:

```console
$ tatr ls :refine
```

Grab a task at the top. See if it's relevant. Maybe close it, maybe
leave a comment. And then remove the `refine` tag from it when I'm
done.

Repeat the process with the next task until I go through all of them.

This process is tedious but you gotta push back against the entropy
growing naturally in the backlog.
