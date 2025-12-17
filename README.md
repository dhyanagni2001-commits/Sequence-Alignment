# Sequence Alignment (Dynamic Programming & Divide-and-Conquer)

This project implements two classic solutions to the **Sequence Alignment** problem:
1) a **basic dynamic programming (DP)** algorithm, and  
2) a **memory-efficient algorithm** that combines DP with **divide-and-conquer**.  

Both methods compute an optimal alignment between two DNA sequences (A, C, G, T) under fixed **gap** and **mismatch** penalties, and report alignment cost, runtime, and memory usage.

---

## Project Overview
- Implements optimal sequence alignment with minimum cost
- Supports two approaches:
  - **Basic DP** (time O(mn), space O(mn))
  - **Memory-efficient** DP + divide-and-conquer (reduced space)
- Handles long inputs via a provided **string generation** procedure
- Produces alignments, cost, runtime (ms), and memory (KB)
- Compares performance of both approaches using plots

---

## Implementation Details
- **Basic algorithm**: `basic.py` (or language equivalent)
- **Memory-efficient algorithm**: `efficient.py` (or language equivalent)
- Fixed parameters (hardcoded):
  - Gap penalty `δ = 30`
  - Mismatch penalties `αpq` (given table)

---

## Input & Output
**Input**
- A text file that generates the two sequences using iterative self-insertion.

**Output (5 lines)**
1. Alignment cost (integer)  
2. Aligned first string (A/C/G/T/_)  
3. Aligned second string (A/C/G/T/_)  
4. Time in milliseconds  
5. Memory usage in KB  

Any optimal alignment (minimum cost) is acceptable.

---

## How to Run
```bash
./basic.sh input.txt output.txt
./efficient.sh input.txt output.txt
