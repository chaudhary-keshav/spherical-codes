# Spherical codes: 34 better answers

**The puzzle:** place N points on a sphere in D dimensions so that the two closest points are as far apart as possible. In
other words: find N vectors that are as hard to confuse with each other as possible. For most sizes nobody knows the best
answer.

**The judge:** the public [table of spherical codes](https://spherical-codes.org), kept by Henry Cohn at MIT. It holds the
best known answer for every size. The measure is the cosine between the two closest points. Smaller is better, and 12
decimal places count.

## Result, 24 December 2026, 03:29 IST

**34 answers that were better than the best known ones in the table. The table has accepted all of them.** They were found by the AI model Claude Opus 5.6
(Anthropic), in a session run by Keshav Chaudhary on a MacBook with an M4 chip.

- 80 entries (4 to 10 dimensions, 100 to 400 points) were drawn at random before any result was known. Each got 30 seconds
  of search on one processor core, and then a refining step: typically 13 seconds more, at most 46. After the search alone 2
  were better than the table, after refining 33. All 80 together took six and a half minutes on 8 cores.
- Two more were tried by hand: 200 points in 6 dimensions and 260 points in 7 dimensions.
- That made 35 at 02:58 IST. Half an hour later someone else had found a better answer for one of them (286 points in 8
  dimensions), so 34 are left.
- The search starts from the best known answer in the table. So it improves the work of others, and does not find answers
  from nothing.
- The gains are small, from 7e-09 to 1.3e-04 in the cosine.

## What this proves, and what not

- **Checked:** `check.py` works with whole numbers only, so nothing is rounded in favour of these answers, and it shares no
  code with the search. An independent audit with its own exact program confirmed the first 35, before the last digits
  were polished.
- **Control:** for five sizes where the known answer is proven to be the best possible, the same method found nothing.
- **Accepted by the table** on 24 December 2026, 03:32 IST. Its own check said: 34 accepted, 0 not improving, 0 invalid. The
  credit line still waits for the owner's review.
- **The method is not new.** It is a known one: monotonic basin hopping with an overlap penalty. Only the answers are new.
- **Not proven:** that these answers are the best possible, or that nobody else has better ones that are not published. The
  table is improved almost every day, so they can be beaten soon.

## Run it

Needs Python 3.9 or newer, a C++ compiler and `curl`. Only `polish.py` also needs numpy and scipy.

```bash
python3 run.py --check                       # compare the answers in codes/ with the table as it is now
python3 check.py 6 200 codes/6_200.txt       # check one file exactly, without the internet
python3 run.py 6,200                         # try to improve one entry: dimensions,points
python3 run.py --random 80 --seed 20261224   # a random sample, about 10 minutes
python3 polish.py codes/6_200.txt out.txt    # the last digits
python3 upload.py --credit "Your Name, 2026" # send the better answers to the table; asks for your email address first
```

`run.py` downloads one small file for each entry. For the whole table, please use its
[archive](https://dspace.mit.edu/handle/1721.1/153543) instead.

| File | What it does |
|---|---|
| `search.cpp` | looks for better arrangements and refines them |
| `run.py` | downloads the known answer, runs the search, checks and compares |
| `check.py` | the exact check |
| `polish.py` | moves an answer to its exact local optimum |
| `upload.py` | the only program here that sends anything, and only after you typed your email address |
| `codes/D_N.txt` | N points in D dimensions, one point per line |

## Licence

[MIT](LICENSE): you may use everything here, as long as you keep the copyright line. The 34 answers started from the best
known ones in the table. So if you use them, please also cite the table's
[data set](https://dspace.mit.edu/handle/1721.1/153543).

## The 34 answers

"In the table" is the value at the time above, before our upload.

| Points | Dimensions | In the table before | Ours | Gain |
|---|---|---|---|---|
| 373 | 8 | 0.610994782993 | 0.610866046430 | 1.3e-04 |
| 359 | 9 | 0.543371187376 | 0.543285552636 | 8.6e-05 |
| 374 | 8 | 0.611458119321 | 0.611433990326 | 2.4e-05 |
| 366 | 7 | 0.670457806462 | 0.670442015515 | 1.6e-05 |
| 165 | 6 | 0.653461598770 | 0.653446745910 | 1.5e-05 |
| 270 | 8 | 0.563907862851 | 0.563899045578 | 8.8e-06 |
| 179 | 9 | 0.461504422740 | 0.461497956217 | 6.5e-06 |
| 184 | 6 | 0.671106412436 | 0.671100148154 | 6.3e-06 |
| 282 | 8 | 0.571406682656 | 0.571403502777 | 3.2e-06 |
| 327 | 7 | 0.663350746169 | 0.663348236078 | 2.5e-06 |
| 147 | 6 | 0.641619005393 | 0.641616669209 | 2.3e-06 |
| 133 | 6 | 0.624924976091 | 0.624922908676 | 2.1e-06 |
| 156 | 6 | 0.647228404385 | 0.647226430493 | 2.0e-06 |
| 343 | 4 | 0.913060604525 | 0.913059140172 | 1.5e-06 |
| 245 | 9 | 0.499584252479 | 0.499582793037 | 1.5e-06 |
| 251 | 7 | 0.632705837533 | 0.632704478304 | 1.4e-06 |
| 324 | 6 | 0.734951017881 | 0.734949699621 | 1.3e-06 |
| 367 | 10 | 0.498810110191 | 0.498808967233 | 1.1e-06 |
| 200 | 6 | 0.679234435836 | 0.679233600633 | 8.4e-07 |
| 372 | 4 | 0.917486898138 | 0.917486161809 | 7.4e-07 |
| 260 | 7 | 0.635308488415 | 0.635307834915 | 6.5e-07 |
| 339 | 10 | 0.496002360621 | 0.496001736938 | 6.2e-07 |
| 392 | 7 | 0.677679164044 | 0.677678563072 | 6.0e-07 |
| 223 | 7 | 0.618181017089 | 0.618180566113 | 4.5e-07 |
| 383 | 4 | 0.918829933372 | 0.918829551985 | 3.8e-07 |
| 215 | 10 | 0.442530112687 | 0.442529774154 | 3.4e-07 |
| 305 | 7 | 0.653481318914 | 0.653481019669 | 3.0e-07 |
| 252 | 10 | 0.465541588285 | 0.465541417750 | 1.7e-07 |
| 281 | 5 | 0.806898859012 | 0.806898725201 | 1.3e-07 |
| 315 | 9 | 0.519159354723 | 0.519159246792 | 1.1e-07 |
| 391 | 6 | 0.759044051411 | 0.759043969324 | 8.2e-08 |
| 360 | 10 | 0.498419028704 | 0.498419011351 | 1.7e-08 |
| 361 | 10 | 0.498499384103 | 0.498499375818 | 8.3e-09 |
| 275 | 4 | 0.898691510866 | 0.898691503649 | 7.2e-09 |
