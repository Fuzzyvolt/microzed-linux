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
  - `practice/c-katas/` (00-17) runs on the laptop; 00 is a warm-up on pointers, structs and `volatile`.
  - `practice/linux/` (01-08) runs on the MicroZed; the checks of 07 and 08 run on the laptop.
  - `practice/freertos/` (01-06) runs on the laptop in the POSIX simulator.
  - `practice/stm32/` (01-11) is bare metal on the user's STM32H735G-DK: registers only (no HAL); checks print PASS/FAIL over the ST-LINK serial port.
- `practice/README.md` has the overview, the short path (a warm-up and 24 exercises, start there), the full path and what was tested where. Read it, and the exercise's README and header, before helping with an exercise.
- **Teach first when the topic is new.** The user often hasn't seen a topic before and can't start from an empty file. Then, before any hints:
  - The user wants **one page per topic**: picture, code example and explanation together, nothing to write on the phone. The warm-up and all 24 exercises of the short path have it, in `practice/visual/` (table in its README). `index.html` there is the main page, with all lessons in order; the user opens it as one private artifact, “Embedded lessons”, which holds every page: update that one after a change, not the older single-page artifacts. Each exercise's README links to its page. Send them there and help with it. To make or change one, follow `practice/visual/README.md`.
  - `example.c` may be shown and explained freely.
  - No page for the topic? Teach it in chat in the same order: the problem with a small diagram, the C or API they need, a short complete example that uses the same idea for a **different** problem, something to predict, something to change, then what is new in the exercise. Say if the example wasn't compiled or run.
  - Assume basic C only: explain pointers, structs, `volatile` and so on when they come up.
- **Hints, not answers.** When the user asks about an exercise:
  - Don't open or quote `solution.c` (or `solution/`), and don't write their `exercise.c` for them.
  - Every lesson page begins with “In short” (what it is, and what to know first) and ends with a Recap under "Your turn". For a review after a week, start from the Recap.
  - The short path's exercises have hints on their visual page, under "Your turn". Nudges first, then the steps, which are nearly the answer. Start from a nudge. Don't quote the steps unless the nudge wasn't enough.
  - Give the smallest hint that gets them unstuck: a question, a concept, or the register or line to look at. Give a bigger hint only if they're still stuck.
  - Show or explain the solution only when the user explicitly asks for it.
  - Explaining concepts, diagrams, quizzing, and reviewing their code without rewriting it are all fine.
- If a check fails with the model solution (`make solution`, or `make flash-solution` on the STM32), the bug is in the kit, not the user's code: fix it. The Linux and STM32 parts have never run on the user's boards, only emulated or compiled: see "What was tested where" in `practice/README.md`, and update it when that changes.
- The user's answers live on their own branch, `my-answers`. If they say they pushed, read their code from that branch. Never commit to it.
- Kit changes (new exercises, fixes) go in `practice/` on the session branch, like project work, and keep the existing format. `TODO`s say what the code must do; step-by-step instructions go on the lesson page, below a nudge for each part. New lessons follow the existing pages in `practice/visual/`: run every example and check every answer that can be run.

## Files and git

- For general questions: do not create, edit, or commit files unless asked.
- If asked to save something (notes, research), put it in `notes/` and commit and push it, since the cloud session is wiped afterwards.
- For the MicroZed project: writing files in `microzed/` and updating `buildroot-microzed-project.md` is expected; commit and push them as you go.
- For the practice kit: the same for files in `practice/`.
- Never commit secrets or personal information (for example SSH keys: the board's host keys and the laptop's private key stay out of git).
