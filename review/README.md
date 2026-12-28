# Daily practice

Ten problems a day, from all the modules you have read, mixed and with new numbers every time.

```bash
./run review/today                        # today's problems
./run review/today --read expectation     # add a module when you have finished reading it
./run review/today --module expectation   # practise one module right now
./run review/today --core 5               # only the first 5 lessons of the core route
./run review/today --stats                # what you know, and what comes back when
```

The [core route](../README.md#the-core-route) is the short way through the book: 36 lessons, numbered. With `--core 5` you practise the lessons 1 to 5,
and nothing from the rest of their modules.

The answer line is a calculator: `1/4`, `25%`, `2^10`, `sqrt(2600)` and `86,400` all work. `q` stops; your progress is saved after
every answer in `review/out/progress.json` (only on your computer).

## What it does, and why

| It does this | Because |
|---|---|
| A problem you solved comes back after 1, 3, 7, 16, 35 and 70 days. | Practice spread over days beats the same practice in one go: $g = 0.28$ in a meta-analysis of 27 maths studies. |
| Problems of different modules are mixed, and you are not told which lesson they belong to. | You learn to *choose* the method, not only to apply it. In a randomised trial with 54 classes, students who practised mixed problems scored 61% on a later test, against 38%. |
| A problem you missed comes back at the end of the session with other numbers, and again tomorrow. | One success is not enough; repeated success on different days is. |
| You see the full solution after every answer, right or wrong. | Practice without feedback can train mistakes. |
| The numbers are new every time. | You should remember the method, not the answer. |

$g$ is the difference in standard deviations. If that makes no sense yet, read [Standardising](../expectation/README.md#standardising). The sources and
the limits of this evidence are in [METHOD.md](../METHOD.md).

The exact waiting times are a sensible choice, not a result of research. Change `WAIT_DAYS` in `schedule.hpp` if you like.

## Add your own problems

Every module has a file `problems.hpp`. A problem is one small function: it draws random numbers, writes the question and the worked solution, and
returns the right answer. Copy one, change it, add it to the list at the end of the file, and run

```bash
./run review/review_check
```

It tries 300 random versions of every problem and checks that the answer is a number, that the lesson exists, and that no text is broken.

| File | What it does |
|---|---|
| `today.cpp` | The program you use every day. |
| `problem.hpp` | What a problem is, and the calculator that reads your answer. |
| `schedule.hpp` | When a problem comes back, and how modules are mixed. |
| `all.hpp` | The list of all modules with their problems. |
| `review_check.cpp` | Tests all of it. |
