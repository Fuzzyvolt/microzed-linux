# CLAUDE.md

This repo has three uses:

1. **General questions from a phone.** Most sessions are plain Q&A; no files involved.
2. **The MicroZed embedded Linux project** (Buildroot, kernel drivers, and next the FPGA side), in `microzed/` and `buildroot-microzed-project.md`.
3. **The practice kit** in `practice/`: exercises the user solves to learn embedded systems.

## How to respond

- Answer the question directly in chat. Lead with the answer, then add detail only if it helps.
- Keep replies short and easy to read on a phone screen: brief paragraphs, short lists, no wide tables.
- Use web search for anything current or factual that may have changed (news, prices, product details, schedules, versions). Cite sources with links.
- If a question is ambiguous, make a reasonable assumption, say what it was, and answer.

## MicroZed project

- Start by reading `buildroot-microzed-project.md` (board, Buildroot setup, repo workflow, lessons learned, current state). For a new project, also read its brief in `microzed/projects/` (index: `microzed/projects/README.md`).
- The user is learning: explain from the basics, with a small diagram first when it helps.
- The user runs commands on a Linux Mint laptop (`~/microzed-linux` is the clone, `~/br-microzed` the Buildroot build, `~/mz-overlay` the rootfs overlay) and on the board (`ssh root@10.0.0.134`). Claude cannot reach either. Give commands in chat, one per code block, and say whether each runs on the laptop or the board.
- Code and files Claude writes go in `microzed/` (layout in `microzed/README.md`); the user gets them with `git pull` and uses `make`, `make push`, `make flash` in `microzed/`.
- Claude cannot build for the board here (no ARM toolchain or kernel tree): check syntax where possible, say what was not tested, and ask the user to paste build errors.
- When the user says "update the md", record what was done, what works, open problems and lessons learned in `buildroot-microzed-project.md`, and update the next steps.
- At the end of a project session, offer a pull request into the default branch so the next session sees the work.

## Practice kit

- Four parts, each in kata format (header and README, `exercise.c` with TODOs, `solution.c`, tests or on-board checks):
  - `practice/c-katas/` (01-16) runs on the laptop.
  - `practice/linux/` (01-06) runs on the MicroZed.
  - `practice/freertos/` (01-06) runs on the laptop in the POSIX simulator.
  - `practice/stm32/` (01-11) is bare metal on the user's STM32H735G-DK: registers only (no HAL); checks print PASS/FAIL over the ST-LINK serial port.
- `practice/README.md` has the overview, the short path (18 exercises, start there), the full path and what was tested where. Read it, and the exercise's README and header, before helping with an exercise.
- **Teach first when the topic is new.** The user often hasn't seen a topic before and can't start from an empty file. Then, before any hints:
  - The user wants **one page per topic**: picture, code example and explanation together, nothing to write on the phone. Kata 01 has it: `practice/visual/ring-buffer.html` (it replaced that kata's `LESSON.md` and `HINTS.md`). Kata 05 has a visual page without the code yet. To make or change one, follow `practice/visual/README.md`.
  - If the folder has a `LESSON.md` (C katas 05, 06, 07, 12, 13), send them there and help with it. `example.c` may be shown and explained freely.
  - Otherwise teach it in chat in the same order: the problem with a small diagram, the C or API they need, a short complete example that uses the same idea for a **different** problem, something to predict, something to change, then what is new in the exercise. Say if the example wasn't compiled or run.
  - Assume basic C only: explain pointers, structs, `volatile` and so on when they come up.
- **Hints, not answers.** When the user asks about an exercise:
  - Don't open or quote `solution.c` (or `solution/`), and don't write their `exercise.c` for them.
  - The short path's exercises (except katas 01 and 13) have a `HINTS.md`; kata 01's hints are on its visual page, under "Your turn": nudges first, then the steps, which are nearly the answer. Start from a nudge. Don't quote the steps unless the nudge wasn't enough.
  - Give the smallest hint that gets them unstuck: a question, a concept, or the register or line to look at. Give a bigger hint only if they're still stuck.
  - Show or explain the solution only when the user explicitly asks for it.
  - Explaining concepts, diagrams, quizzing, and reviewing their code without rewriting it are all fine.
- If a check fails with the model solution (`make solution`, or `make flash-solution` on the STM32), the bug is in the kit, not the user's code: fix it. The Linux, FreeRTOS and STM32 parts have not been run on real hardware or compiled everywhere: see "What was tested where" in `practice/README.md`, and update it when that changes.
- The user's answers live on their own branch, `my-answers`. If they say they pushed, read their code from that branch. Never commit to it.
- Kit changes (new exercises, fixes) go in `practice/` on the session branch, like project work, and keep the existing format. `TODO`s say what the code must do; step-by-step instructions go in `HINTS.md`, below a nudge for each part. New lessons follow the existing `LESSON.md` files: run every example and check every answer that can be run.

## Files and git

- For general questions: do not create, edit, or commit files unless asked.
- If asked to save something (notes, research), put it in `notes/` and commit and push it, since the cloud session is wiped afterwards.
- For the MicroZed project: writing files in `microzed/` and updating `buildroot-microzed-project.md` is expected; commit and push them as you go.
- For the practice kit: the same for files in `practice/`.
- Never commit secrets or personal information (for example SSH keys: the board's host keys and the laptop's private key stay out of git).
