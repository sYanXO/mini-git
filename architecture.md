# Mini-Git Architecture

> A ground-up reimplementation of Git's core data model and commands, designed for clarity.

---

## Overview

Mini-Git is organized into **four distinct layers**, each with a single responsibility. Data flows downward through the stack: the CLI parses input, command handlers orchestrate logic, core subsystems manage Git's data model, and a thin I/O layer handles all disk access.

```
┌─────────────────────────────────┐
│           CLI Layer             │  ← parses input, routes commands
├─────────────────────────────────┤
│       Command Handlers          │  ← orchestrates per-command logic
├────────┬──────────┬─────────────┤
│ Object │  Index   │    Refs     │  ← core subsystems
│ Store  │(staging) │ (branches)  │
├────────┴──────────┴─────────────┤
│       Filesystem I/O            │  ← all disk reads / writes
└─────────────────────────────────┘
```

---

## Layers

### 1. CLI Layer

The user's entry point. When someone types `mgit commit`, this layer reads the input string, determines which command was requested, parses any flags (like `-m "message"`), and hands control off to the appropriate handler.

It contains **zero business logic** — think of it as a receptionist that greets the input and routes it.

### 2. Command Handlers

Each command (`init`, `add`, `commit`, `log`, etc.) gets its own handler. The handler knows the *story* of what needs to happen.

For example, `commit` knows it needs to:

1. Read the current index
2. Build a tree object from it
3. Create a commit object pointing to that tree
4. Update the current branch ref to point to the new commit

Handlers orchestrate by calling into the three core subsystems below — they never perform raw file I/O themselves.

### 3. Core Subsystems

This is the heart of Git's design. Understanding these three things is basically understanding Git.

#### Object Store

Git's fundamental insight: every piece of content — a file snapshot, a directory listing, a commit — is stored as an **immutable object**, addressed by the SHA-1 hash of its content.

There are three object types:

| Type     | Description                                                                 |
| -------- | --------------------------------------------------------------------------- |
| **Blob** | Raw file contents.                                                          |
| **Tree** | A directory listing — a list of `(filename, blob/tree SHA)` pairs.          |
| **Commit** | A pointer to a root tree + parent commit(s) + metadata (author, message). |

Once written, objects **never change**. The SHA serves as both the address and the integrity check — this is what makes Git so reliable.

#### Index (Staging Area)

The index is what makes `git add` distinct from `git commit`. It's essentially a flat list: for each tracked file, it stores the **path** and the **SHA of the blob** representing its current staged content.

- **`mgit add <file>`** → hash the file contents, write a blob to the object store, update this `path → SHA` entry in the index.
- **`mgit commit`** → read the entire index and build a tree from it.

The index is the *"proposed next commit"* at all times.

#### Refs

Git needs a way to give human-readable names to commits, because SHA hashes are unworkable to navigate by hand.

- A **ref** is simply a file whose contents is a commit SHA.
- A **branch** like `main` is literally just a file `.mgit/refs/heads/main` containing something like `a3f2c1...`.
- **`HEAD`** is a special ref that usually points to a branch name (a *symbolic ref*), e.g. `ref: refs/heads/main`.

When you make a commit, the current branch ref gets updated to the new commit SHA automatically.

### 4. Filesystem I/O

All actual reading and writing of bytes goes through this deliberately separated layer. The subsystems above never call `fs.readFileSync` directly — they ask this layer to do it.

The benefit: if you ever wanted to swap the storage backend (say, an in-memory store for testing), you only touch this layer.

---

## The `.mgit/` Directory Layout

Everything above maps directly to files on disk:

```
.mgit/
├── HEAD              # Current branch pointer (e.g. "ref: refs/heads/main")
├── config            # Repo-level settings (author name, etc.)
├── index             # The entire staging area (flat path → SHA list)
├── objects/          # Content-addressed object store
│   ├── a3/           # First two chars of SHA as directory name
│   │   └── f2c1...   # Remaining chars as filename
│   └── ...
└── refs/
    ├── heads/        # One file per branch
    │   └── main      # Contains the SHA of the branch's latest commit
    └── tags/         # One file per tag
```

> [!TIP]
> The `objects/` directory uses the same sharding trick as real Git — the first two hex characters of the SHA become a subdirectory name, keeping any single directory from growing too large.

---

## The Key Insight

A commit is just a **chain of pointers**:

```
branch ref → commit SHA → (tree SHA + parent commit SHA) → tree of blob SHAs → actual file contents
```

Following that chain from any commit gives you the **complete snapshot** of the repo at that moment in time.

That's the whole data model.