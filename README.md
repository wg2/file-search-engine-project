# Systems Programming

A full-stack file search engine built incrementally in C and C++ across four homework assignments. Each layer builds on the previous, culminating in a multithreaded HTTP-based full-text search server.

---

## HW0 — Warm-up

Basic C hello-world program and GDB debugging introduction.

## HW1 — C Data Structures

Implements foundational **LinkedList** and **HashTable** data structures in C. These are generic, chained-bucket containers used as building blocks by all later assignments.

- `LinkedList.c` / `LinkedList.h` — doubly-linked list with iterator support
- `HashTable.c` / `HashTable.h` — chained hash table built on top of LinkedList

## HW2 — File Crawling & In-Memory Search Index

Builds on HW1 to crawl a file system and construct an in-memory inverted index:

- **CrawlFileTree** — recursively walks a directory tree
- **FileParser** — tokenizes file contents into words
- **DocTable** / **MemIndex** — an in-memory inverted index mapping words to documents
- **searchshell** — an interactive command-line search shell for querying the index

## HW3 — On-Disk Index (Read/Write)

Persists the in-memory index to a custom binary file format and reads it back using memory-mapped I/O:

- **WriteIndex** — serializes the in-memory index to a binary index file
- **Readers** (`FileIndexReader`, `HashTableReader`, `DocTableReader`, `IndexTableReader`, `DocIDTableReader`) — memory-mapped readers that query the on-disk index without loading it entirely into RAM
- **QueryProcessor** — processes multi-word queries against one or more index files
- **buildfileindex** — CLI tool to build a disk-based index from a file tree
- **filesearchshell** — CLI tool to query disk-based indices

## HW4 — Multithreaded HTTP Search Server

Wraps everything into a web server that serves static files and handles search queries over HTTP:

- **ServerSocket** — low-level TCP socket setup (IPv4/IPv6)
- **HttpConnection** — parses HTTP requests and writes responses
- **HttpServer** — routes requests: serves static files and handles `/query?terms=...` search requests against the HW3 index
- **ThreadPool** — dispatches incoming connections to a pool of worker threads
- **http333d** — the main server binary

---

## Architecture

Each homework produces a static library (`libhw1/`, `libhw2/`, `libhw3/`) that is linked into subsequent assignments:

```
HW1 (C data structures)
 └─► HW2 (file crawler + in-memory index)
      └─► HW3 (on-disk index format)
           └─► HW4 (HTTP search server)
```

## Building

Each homework directory contains its own `Makefile`. To build a specific assignment:

```bash
cd hw<N>
make
```

## Testing

Unit tests use Google Test (`gtest/`). To run tests for a specific assignment:

```bash
cd hw<N>
make test_suite
./test_suite
```
