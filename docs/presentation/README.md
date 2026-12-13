# The presentation

8 slides, about 2 minutes, for CS-250 with Dr. Qaiser Riaz. Four people speak, two slides each:

| Speaker | Slides | Time |
|---|---|---|
| Syed Muhammad Nadey Ali | 1 and 2: the cover, the question | 0:00 to 0:26 |
| Maarij Moeen | 3 and 4: the lessons, the campus | 0:28 to 0:56 |
| Abdullah Farhan | 5 and 6: the exercises, the game | 0:58 to 1:26 |
| Shayyan Ahmad Siddique | 7 and 8: the answer, the end | 1:28 to 1:59 |

The names are in `NAMES` and the instructor in `INSTRUCTOR`, in `source/script.mjs`. Who speaks on which slide is the 1 to 4 in `SAY` in the same file. The cover, the speaker notes, the times and the script follow from there.

| File | What it is |
|---|---|
| `DSA-Campus-slides.pptx` | **For PowerPoint.** The clips are inside and start by themselves, each slide's words and speaker are in its notes, and every word can be changed. Right arrow: next. Each speaker's two slides are a section of their own. |
| `DSA-Campus-script.pdf` | Who says what, with a small picture of each slide, and short answers if sir asks a question |
| `DSA-Campus-slides.html` | The same slides for a laptop without PowerPoint. Open it in Chrome. It needs no internet. F: full screen. Right arrow or a click: next. Left arrow: back. R: play the slide again. |
| `DSA-Campus-slides.pdf` | The same slides without motion, to print or to send |

The older 5-minute version (11 slides, Nadey and Shayyan) is online: the [slides](https://claude.ai/artifact/K9SweavocLp3PQ5TBtPrhz) and the [script](https://claude.ai/artifact/DoSWByBuWK6pmWof7JLWFb).

## Where the facts come from
- Obama at Google: Google's post [Candidates at Google: Barack Obama](https://publicpolicy.googleblog.com/2007/11/candidates-at-google-barack-obama.html) (15 November 2007) and the transcript on [Ken Shirriff's blog](https://righto.com/2012/11/obama-on-sorting-1m-integers-bubble.html).
- The sort times on slide 7: measured on a MacBook with `node tools/bench.mjs <test> <line> 1000000`, the engine's own speed test. Bubble sort (`0 0`) took 3,066,796 ms on 6 December 2026, so 51 minutes. Merge sort (`0 3`) 0.13 s. The bubble time is kept in `source/bubble.json`.
- 37 of 37 programs print the same as g++ (in the script's answers): `make test`.
- The failing case on slide 5: the checker on the exercise "Insert into an array", with the loop that starts at the front.
- The style of the slides (one sentence, one picture, no lists): the [assertion-evidence method](https://writing.engr.psu.edu/research.html) of Michael Alley, Penn State.

## Change something
The names, the words and the times are in `source/script.mjs`, the slides in `source/build.mjs`, the questions and answers of the script in `source/script-pdf.mjs`. Then:

```bash
node docs/presentation/source/make.mjs
```

This writes the HTML, the two PDFs and the PowerPoint file again, so changes made by hand in PowerPoint are lost: save such a file under another name. The PowerPoint file needs Python once: `python3 -m venv .cache/ppt/env && .cache/ppt/env/bin/pip install python-pptx fonttools brotli`. `source/measure.mjs` measures the finished slides in the browser, and `source/powerpoint.py` builds them again from real text boxes and shapes, with the fonts inside the file.

The clips are filmed from the app, frame by frame, by `node docs/presentation/source/film.mjs .cache/deck-media` (what each clip shows is in `source/shots.mjs`). Their ids for the online slides are in `source/media.json`.
