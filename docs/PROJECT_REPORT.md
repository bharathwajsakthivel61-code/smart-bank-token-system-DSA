# Smart Bank Token System — Project Report

## Abstract

The Smart Bank Token System is a console-based application written in the C
programming language. It manages customer tokens for a bank branch with three
service counters. Customers may use a regular lane or a priority lane reserved
for senior citizens, VIP customers and differently-abled visitors. The project
demonstrates the practical use of a circular queue, a priority heap, a hash
table, a binary search tree and a stack.

A browser-based dashboard and a branch TV display are included as a visual
demonstration of the same workflow.

## Objectives

1. Replace a manual token counter with a simple, reliable digital queue.
2. Give priority customers faster service without breaking FIFO order within a
   lane.
3. Store customer visit history by account number.
4. Produce branch statistics such as average waiting time and service counts.
5. Show how classic data structures solve a real-world scheduling problem.

## Existing system

In a manual system, customers collect a paper token and wait for a staff member
to call the number. Priority handling is ad hoc, waiting time is unknown and
there is no easy way to produce a report for the day.

## Proposed system

The proposed application issues a numbered token, places it in the correct
lane, and lets a counter call the next customer. The operator marks the service
complete when the customer leaves. All actions are reflected on a live queue
board and in the reports module.

## Modules

### 1. Token issue module

Reads the account number, customer name and service. If the account already
exists, the customer name and priority preference are loaded from the hash
table. A new token is created with a sequential number and an issue timestamp.
The token is inserted into the regular queue or the priority heap.

### 2. Counter / calling module

The operator selects a counter. If the counter is free, the application removes
the highest-priority token from the priority heap. If the priority lane is
empty, the oldest regular token is removed from the circular queue.

### 3. Service completion module

The current token is marked completed, the service duration is recorded, and
the token is inserted into the binary search tree of completed tokens. Counter
statistics are updated.

### 4. Search module

A token can be found by number. A customer can be found by account number and
the session's tokens for that account are listed.

### 5. Reports module

An in-order traversal of the binary search tree visits completed tokens in
sorted token-number order and accumulates:

* Completed count and priority count.
* Average waiting time (issue to call).
* Average service time (call to completion).
* Service-wise counts.
* Counter-wise performance.

### 6. Undo module

Every call and completion pushes an action onto a stack. Undo reverses the most
recent action:

* Undo call → token returns to its lane and the counter becomes free.
* Undo completion → the token returns to the counter as "serving".

### 7. Website and TV display module

A browser front end demonstrates the same branch rules through a shared saved
queue (localStorage):

* **Desk dashboard** — issue, call, complete, undo, search, register, reports,
  CSV export and printing.
* **Branch TV display** (`tv.html`) — large "now serving" panels for the three
  counters, the next tokens in the queue, a notices ticker and an announcement
  overlay.
* **Sound** — when a token is called, the TV plays a generated three-note chime
  followed by a spoken announcement: "Token number 8. Please proceed to counter
  3." The chime is produced with the Web Audio API and the voice uses the
  browser's speech synthesis; no audio files are required.
* **Sync** — the TV reads the queue every second and on storage events, so a
  call made on the desk is announced on the monitor almost immediately.

## Data structures and algorithms

### Circular queue — regular lane

An array of token pointers with `front` and `count` fields. The rear position is
computed as `(front + count) % capacity`. Enqueue and dequeue are O(1) and the
array space is reused.

### Max heap — priority lane

A complete binary tree stored in an array. The comparator gives a higher rank
to priority tokens, and among equal priorities the smaller token number wins.
Insertion performs sift-up; removal performs sift-down. Both are O(log n).

### Hash table — customer records

An array of 211 buckets. The account string is hashed with the djb2 algorithm
and collisions are resolved by separate chaining. Lookup, insert and update are
O(1) on average.

### Binary search tree — completed token archive

Each completed token is inserted by token number. In-order traversal produces a
sorted list for reports. Average search/insert/delete is O(log n); the worst
case is O(n) for an unbalanced tree.

### Stack — undo history

A dynamic array of `Action` records with a top index. Push and pop are O(1).

## Overall flow

```
Start
  |
  +--> load customers from data/customers.txt
  |
  +--> main menu
         |
         +--> 1 Issue token ----> regular queue / priority heap
         +--> 2 Call next ------> heap first, then queue
         +--> 3 Complete -------> BST archive + counter stats
         +--> 4 Search ---------> hash table / token list
         +--> 5 Live board -----> counters + lanes
         +--> 6 Reports --------> BST in-order traversal
         +--> 7 Undo -----------> pop action stack
         +--> 8 Save -----------> customer hash table to file
         +--> 9 Help
         +--> 0 Exit -----------> save + free memory
```

## Testing performed

| Test | Expected result | Status |
| --- | --- | --- |
| Issue regular token | Token joins regular lane | Pass |
| Issue priority token | Token joins priority lane | Pass |
| Call next with both lanes filled | Priority token is called first | Pass |
| Complete service | Token moves to BST, counter becomes idle | Pass |
| Search existing account | Customer record and tokens shown | Pass |
| Undo call | Token returns to the correct lane | Pass |
| Undo completion | Token is serving again | Pass |
| Restart application | Customer records reload from file | Pass |
| Invalid menu / account input | Friendly validation message | Pass |
| TV display load | Three counters, next queue and ticker render | Pass |
| New token called | Announcement overlay shows token and counter; chime plays | Pass |
| Desk → TV sync | Same queue state in both pages | Pass |
| Sound off | No chime or speech until re-enabled | Pass |

## Limitations and future scope

* The console version stores only customer records; token history is kept for
  the session. A database could persist the full history.
* Counters cannot be closed or reassigned from the menu.
* A GUI or web front end connected to a backend API would be the next step.
* Estimated wait uses the historical average service time rather than a live
  prediction model.

## Conclusion

The project shows how a small set of fundamental data structures can model a
bank token queue cleanly. The circular queue preserves fairness, the heap adds
priority handling, the hash table makes customer lookup fast, the BST supports
sorted reporting, and the stack gives the operator a safe undo option.
