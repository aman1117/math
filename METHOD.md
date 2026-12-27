# How this book teaches, and the evidence behind it

Every lesson here has the same shape. The shape was chosen from research on how people learn mathematics, not from taste. This page shows
the evidence, how strong it is, and where it stops.

A word on the numbers: $g$ and $d$ measure the difference between two groups of students in standard deviations
([Standardising](expectation/README.md#standardising)). 0.2 is small, 0.5 is clearly visible, 0.8 is large. The bracket is a 95% confidence interval
([Confidence intervals](statistics/README.md#confidence-intervals)). If it contains 0, the effect may not exist.

## The shape of a lesson

| Part | What you find there | Why it is there |
|---|---|---|
| **The question.** | A real situation from the `ml` or `system-design` repo, often with a guess to make. | One short question before the explanation helps you remember *that* point. It does not help with other points, so there is only one. [1] |
| **Small example.** | A complete solution with numbers so small that you can check them by hand. | Worked examples are the best-supported way to start: $g = 0.48\ [0.36, 0.60]$ over 55 maths studies. [2] |
| **A picture** | One figure per idea, with the labels next to the things they name, and a line "What to look at". | Text plus a relevant picture beats text alone, $g = 0.39\ [0.26, 0.51]$. [3] Labels far away from the picture cost attention, $g = 0.63$ for keeping them together. [4] |
| **In symbols.** | The formula, read aloud in words, with every symbol tied to a number of the example. | Symbols are explained at the place where they first appear. That this works better than a symbol table is plausible, but we found no direct test of it. |
| **Why it is true.** | A proof or an honest reason in small steps, first with numbers and then in general. | Knowing why lets you rebuild a formula that you have forgotten, and see when it does not apply. |
| **Careful.** | One typical wrong idea, marked as wrong, with a counterexample. | Naming and refuting a wrong idea works better than ignoring it: $g = 0.37\ [0.26, 0.47]$ in science texts. [5] |
| **Your turn.** | One problem like the example, with a hidden solution. | An example followed by your own attempt. The first problems of a module leave only the last step to you; fading out the help like this improved similar problems in three experiments. [6] |
| **Where it is used.** | Links to the exact sections of both repos. | So you can go from a lesson to its use, and back. |

At the end of a module there is **mixed practice** and an **interview check**. For the days after that there is [daily practice](review/README.md).

## What helps most

If you only do three things, do these. They have the strongest support for mathematics:

1. **Study a solved example before you solve problems yourself.** [2]
2. **Spread practice over days** instead of doing it all at once: $g = 0.28\ [0.19, 0.38]$ over 27 studies. [7]
3. **Mix different kinds of problems.** In a randomised trial with 54 classes, the students who had practised mixed problems scored 61% on a surprise test
   a month later; those who had practised one kind at a time scored 38% ($d = 0.83$). [8] It feels harder, and that is the point.

`./run review/today` does 2 and 3 for you.

## What we did not rely on

Honest limits, because a page like this can easily claim too much:

- **Testing yourself** clearly helps memory in general. For mathematics alone the evidence is still open: $g = 0.18\ [-0.07, 0.44]$ contains 0. [7]
- **Going from concrete objects to symbols step by step** sounds convincing, but in experiments with college students it was not better than starting with the
  formula. [9] We use small examples because worked examples help, not because of this idea.
- **Explaining each step to yourself** helps in many subjects ($g = 0.55$ [10]), but in maths studies examples with such prompts did not do better. [2] So we ask for it
  only once in a while, as an option.
- **Learning styles** ("I am a visual learner") play no role here. A large review found no good evidence that teaching in a person's preferred style helps. [12] Every lesson
  uses words, numbers, a picture and code, for everybody.
- Most of these studies tested students in schools and universities. You are an adult who learns alone and programs. The findings probably carry over, but nobody has
  proved it for exactly your situation.

One finding deserves its own line. With **Bayes' rule**, counts ("90 of 1,089 alerts are real") are much easier than percentages, and this has been shown in 35 papers. [11] So
the lesson on [Bayes' rule](probability/README.md#bayes-rule-with-counts) starts with counts.

## How to use a lesson

1. Read the question and make a guess. A wrong guess is fine.
2. Follow the example with pen and paper. Don't just nod.
3. Read the formula aloud, in words.
4. Cover the page and do *Your turn*. Then open the answer.
5. Run the program. Change one number, predict what happens, run it again.
6. Tell somebody (or an empty room) why the formula is true.
7. Add the module to your daily practice: `./run review/today --read <module>`.

One lesson a day with practice is better than a whole module on Sunday.

## Sources

1. King-Shepard et al. (2025). The effect of prequestions on learning: a multilevel meta-analysis. *Educational Psychology Review* 37, 115. [ERIC](https://eric.ed.gov/?id=EJ1499314)
2. Barbieri et al. (2023). A meta-analysis of the worked examples effect on mathematics performance. *Educational Psychology Review* 35, 11. [doi](https://doi.org/10.1007/s10648-023-09745-1)
3. Guo et al. (2020). Do you get the picture? A meta-analysis of the effect of graphics on reading comprehension. *AERA Open* 6(1). [doi](https://doi.org/10.1177/2332858420901696)
4. Schroeder & Cenkci (2018). Spatial contiguity and spatial split-attention effects in multimedia learning environments: a meta-analysis. *Educational Psychology Review* 30, 679–701. [doi](https://doi.org/10.1007/s10648-018-9435-9)
5. Danielson et al. (2025). The effectiveness of refutation text in confronting scientific misconceptions: a meta-analysis. *Educational Psychologist* 60(1), 23–47. [doi](https://doi.org/10.1080/00461520.2024.2365628)
6. Renkl et al. (2002). From example study to problem solving: smooth transitions help learning. *Journal of Experimental Education* 70(4), 293–315. [doi](https://doi.org/10.1080/00220970209599510)
7. Murray, Horner & Göbel (2025). A meta-analytic review of the effectiveness of spacing and retrieval practice for mathematics learning. *Educational Psychology Review* 37, 75. [doi](https://doi.org/10.1007/s10648-025-10035-1)
8. Rohrer et al. (2020). A randomized controlled trial of interleaved mathematics practice. *Journal of Educational Psychology* 112(1), 40–52. [doi](https://doi.org/10.1037/edu0000367)
9. Braithwaite & Goldstone (2013). Integrating formal and grounded representations in combinatorics learning. *Journal of Educational Psychology* 105(3), 666–682. [doi](https://doi.org/10.1037/a0032095)
10. Bisra et al. (2018). Inducing self-explanation: a meta-analysis. *Educational Psychology Review* 30, 703–725. [doi](https://doi.org/10.1007/s10648-018-9434-x)
11. McDowell & Jacobs (2017). Meta-analysis of the effect of natural frequencies on Bayesian reasoning. *Psychological Bulletin* 143(12), 1273–1312. [doi](https://doi.org/10.1037/bul0000126)
12. Pashler, McDaniel, Rohrer & Bjork (2008). Learning styles: concepts and evidence. *Psychological Science in the Public Interest* 9(3), 105–119. [doi](https://doi.org/10.1111/j.1539-6053.2009.01038.x)
