# Inkwell

A desktop note-taking application in C++ and Qt 6, built around a full-text
search index written from scratch — an inverted index with TF-IDF ranking and
prefix matching, rather than a linear scan or SQLite's built-in FTS.

> **How this was built:** the code in this repository was written by an AI coding
> assistant (Claude Code), not by me. I use the project to learn how its
> algorithms and tools work. Code I wrote myself is in
> [Student-Management](https://github.com/mhmdkhalid/Student-Management) and
> [Patient-Queue-Management](https://github.com/mhmdkhalid/Patient-Queue-Management).

![Inkwell main window](docs/screenshot-main.png)

Typing a partial word narrows the list immediately — `inde` already finds
*Inverted index*, before the word is finished:

![Search as you type](docs/screenshot-search.png)

## Features

- Create, edit and delete notes, stored in SQLite
- Full-text search across titles and bodies, updating on every keystroke
- Prefix matching, so results appear mid-word
- Relevance ranking — rare words count for more than common ones
- Auto-save 800 ms after typing stops, and on close
- Notes ordered by most recently edited

## Build

Requires Qt 6, CMake 3.21+ and a C++17 compiler.

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x.x/<kit>
cmake --build build
./build/inkwell
```

Notes are stored in the platform's application-data directory
(`%APPDATA%/Inkwell/Inkwell/inkwell.db` on Windows), not next to the executable.

Run the tests with:

```bash
ctest --test-dir build --output-on-failure
```

## Architecture

```
src/
├── core/      pure C++ — no Qt at all
│   ├── Tokenizer          text → normalised terms
│   ├── InvertedIndex      term → posting list
│   ├── SearchEngine       query → ranked results
│   ├── NoteRepository     storage interface (abstract)
│   └── NoteService        keeps storage and index in step
├── storage/
│   └── SqliteNoteRepository   implements NoteRepository, via Qt SQL
└── ui/
    ├── NoteListModel      QAbstractListModel over std::vector<Note>
    └── MainWindow         widgets and wiring
```

Two decisions shape everything else.

**`core/` does not depend on Qt.** The search logic is plain standard-library
C++, so it can be tested without constructing a GUI — the four core test suites
run in well under a second. Dependencies point one way only: `storage` and `ui`
depend on `core`, never the reverse.

**Storage is an interface, not a class.** `NoteRepository` is declared in `core/`
and mentions no database, no SQL and no Qt. `SqliteNoteRepository` implements it
from `storage/`. `NoteService` therefore has no idea SQLite exists — which is why
its tests run the entire application against a `std::map` standing in as a fake
repository, with no database and nothing to clean up. `main()` is the only place
that decides which implementation is actually used.

`NoteService` exists so that the database and the in-memory index cannot drift
apart. Every write goes through it. If the UI wrote to SQLite directly, the index
would quietly go stale and search would start returning notes that no longer
exist — a bug prevented here by construction rather than by remembering to be
careful.

## How search works

The obvious implementation scans every note on every keystroke, at a cost
proportional to the total size of all notes. An **inverted index** turns that
around and stores, for each term, the notes containing it:

```
"index"    → [ (note 2, ×1), (note 7, ×3) ]
"inverted" → [ (note 2, ×1) ]
```

A lookup then costs `O(log V)` in the number of distinct terms, and only notes
that actually match are ever touched. That is also why there is no debounce timer
on the search box: a query is answered in microseconds, so there is nothing to
throttle.

**Why `std::map` and not `std::unordered_map`.** A hash map would give `O(1)`
exact lookup instead of `O(log V)`. But it stores terms in no particular order,
and search-as-you-type needs prefix matching. Because `std::map` keeps terms
sorted, every term sharing a prefix forms one contiguous range that
`lower_bound()` jumps straight to. Ordered iteration was worth more here than
constant-time lookup. Only the final query term is treated as a prefix — earlier
terms are complete words the user has already finished.

**Ranking is TF-IDF.** Term frequency is divided by note length, so a long note
does not win merely for being long. Inverse document frequency weights rare terms
above common ones: a word appearing in every note narrows nothing down, while one
appearing in a single note points straight at it. Multi-term queries use AND —
every term must match — and scores are summed across terms.

**Why not SQLite FTS5?** SQLite ships a full-text search extension that would
have handled all of this. Building the index instead of calling one was the
point of the project: it shows how the data structure works. It also gave direct
control over ranking and prefix behaviour. In production, FTS5 is the right choice.

## Testing

43 test cases across 5 suites, run under CTest.

| Suite | Covers |
|---|---|
| `tokenizer` | normalisation, separators, UTF-8 words, empty input |
| `invertedindex` | postings, re-indexing, removal, prefix ranges |
| `searchengine` | AND semantics, prefix matching, TF-IDF ordering |
| `noteservice` | index/storage consistency, including a simulated write failure |
| `sqliterepository` | CRUD round-trips, ordering, SQL injection, non-ASCII text |

Two worth pointing out. `storesTextThatLooksLikeSql` inserts a note titled
`'); DROP TABLE notes;--` and then asserts the table still exists — if values
were concatenated into the SQL instead of bound as parameters, that test would
destroy the table and fail. And `failedStorageWriteLeavesIndexUntouched` forces
the repository to reject a write, then checks that no phantom entry was left in
the search index; a fake repository makes that easy to provoke, where a real
database would not.

## Known limitations

- **No stopword list.** IDF reduces the weight of very common words but does not
  remove them, so a note consisting largely of one common word still ranks for it.
- **Non-ASCII text is not case-folded.** UTF-8 words survive tokenisation intact,
  but `Über` and `über` remain two distinct terms. Correct Unicode case folding
  needs a real Unicode table such as ICU.
- **The index is rebuilt from scratch at startup** rather than persisted. Fine for
  thousands of notes; it would need to be stored for very large collections.
- **The whole corpus is held in memory.** Reasonable for personal notes, not for
  an unbounded archive.
- **No undo**, and deletion is permanent.

## Built with

C++17 · Qt 6 (Widgets, SQL, Test) · SQLite · CMake · Ninja
