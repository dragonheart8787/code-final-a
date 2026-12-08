#!/usr/bin/env python3
"""Independent re-implementation of EcoSim Classic Mode, used only to cross-check
the C++ code (golden hashes in tests/test_classic_golden.cpp).

It is written from the rules in SPEC.md / docs/ASSUMPTIONS.md, with its own
Mersenne Twister, and shares no code with the C++ implementation.
Usage: python3 scripts/crosscheck_classic.py
Prints the per-turn state hashes for the two golden configurations.
"""

MASK32 = 0xFFFFFFFF
ROWS, COLS = 24, 80
# Direction numbers 0..7:  0 1 2 / 7 X 3 / 6 5 4  as (d_row, d_col).
DIRS = [(-1, -1), (-1, 0), (-1, 1), (0, 1), (1, 1), (1, 0), (1, -1), (0, -1)]
PRODUCER, CONSUMER = 1, 2


class MT19937:
    """Standard 32-bit Mersenne Twister, seeded like std::mt19937(seed)."""

    def __init__(self, seed):
        self.mt = [0] * 624
        self.mt[0] = seed & MASK32
        for i in range(1, 624):
            prev = self.mt[i - 1]
            self.mt[i] = (1812433253 * (prev ^ (prev >> 30)) + i) & MASK32
        self.index = 624

    def next_u32(self):
        if self.index >= 624:
            for i in range(624):
                y = (self.mt[i] & 0x80000000) | (self.mt[(i + 1) % 624] & 0x7FFFFFFF)
                value = self.mt[(i + 397) % 624] ^ (y >> 1)
                if y & 1:
                    value ^= 0x9908B0DF
                self.mt[i] = value
            self.index = 0
        y = self.mt[self.index]
        self.index += 1
        y ^= y >> 11
        y ^= (y << 7) & 0x9D2C5680
        y ^= (y << 15) & 0xEFC60000
        y ^= y >> 18
        return y & MASK32


class Sim:
    def __init__(self, seed):
        self.rng = MT19937(seed)
        self.turn = 0
        self.next_id = 1
        self.grid = [[0] * COLS for _ in range(ROWS)]
        self.cr = {}  # id -> dict(kind,row,col,age,timer,hunger)

    # -- random helpers (unbiased rejection sampling, Fisher-Yates) ----------
    def below(self, n):
        if n == 1:
            return 0
        limit = (1 << 32) - ((1 << 32) % n)
        x = self.rng.next_u32()
        while x >= limit:
            x = self.rng.next_u32()
        return x % n

    def shuffle(self, items):
        for i in range(len(items) - 1, 0, -1):
            j = self.below(i + 1)
            items[i], items[j] = items[j], items[i]

    # -- world ---------------------------------------------------------------
    def place(self, kind, r, c):
        cid = self.next_id
        self.next_id += 1
        self.cr[cid] = dict(id=cid, kind=kind, row=r, col=c, age=0, timer=0, hunger=0)
        self.grid[r][c] = cid
        return cid

    def populate(self, producers, consumers):
        cells = [(r, c) for r in range(ROWS) for c in range(COLS)]
        self.shuffle(cells)
        for k in range(producers):
            self.place(PRODUCER, *cells[k])
        for k in range(consumers):
            self.place(CONSUMER, *cells[producers + k])

    def neighbors(self, r, c):
        out = []
        for dr, dc in DIRS:
            rr, cc = r + dr, c + dc
            if 0 <= rr < ROWS and 0 <= cc < COLS:
                out.append((rr, cc))
        return out

    def try_child(self, kind, r, c):
        empties = [(rr, cc) for rr, cc in self.neighbors(r, c) if self.grid[rr][cc] == 0]
        if not empties:
            return False
        rr, cc = empties[self.below(len(empties))]
        self.place(kind, rr, cc)
        return True

    def remove(self, cid):
        c = self.cr.pop(cid)
        self.grid[c["row"]][c["col"]] = 0

    def move(self, c, rr, cc):
        self.grid[c["row"]][c["col"]] = 0
        c["row"], c["col"] = rr, cc
        self.grid[rr][cc] = c["id"]

    # -- one turn --------------------------------------------------------------
    def step(self):
        self.turn += 1
        producers = sorted(i for i, c in self.cr.items() if c["kind"] == PRODUCER)
        consumers = sorted(i for i, c in self.cr.items() if c["kind"] == CONSUMER)
        self.shuffle(producers)
        for cid in producers:
            if cid not in self.cr:
                continue
            c = self.cr[cid]
            c["age"] += 1
            c["timer"] += 1
            empties = [(rr, cc) for rr, cc in self.neighbors(c["row"], c["col"])
                       if self.grid[rr][cc] == 0]
            if empties:
                rr, cc = empties[self.below(len(empties))]
                self.move(c, rr, cc)
            if c["timer"] >= 4:
                if self.try_child(PRODUCER, c["row"], c["col"]):
                    c["timer"] = 0
        self.shuffle(consumers)
        for cid in consumers:
            if cid not in self.cr:
                continue
            c = self.cr[cid]
            c["age"] += 1
            options = []
            for rr, cc in self.neighbors(c["row"], c["col"]):
                occ = self.grid[rr][cc]
                if occ == 0 or self.cr[occ]["kind"] == PRODUCER:
                    options.append((rr, cc))
            ate = False
            if options:
                rr, cc = options[self.below(len(options))]
                occ = self.grid[rr][cc]
                if occ != 0:
                    self.remove(occ)
                    ate = True
                self.move(c, rr, cc)
            if ate:
                c["hunger"] = 0
                self.try_child(CONSUMER, c["row"], c["col"])
            else:
                c["hunger"] += 1
                if c["hunger"] >= 4:
                    self.remove(cid)

    # -- hash (FNV-1a 64, 32-bit values fed as little-endian bytes) -----------
    @staticmethod
    def _add_u32(h, v):
        for i in range(4):
            h ^= (v >> (8 * i)) & 0xFF
            h = (h * 1099511628211) & 0xFFFFFFFFFFFFFFFF
        return h

    def state_hash(self):
        h = 14695981039346656037
        for v in (self.turn, self.next_id, len(self.cr)):
            h = self._add_u32(h, v)
        for cid in sorted(self.cr):
            c = self.cr[cid]
            for v in (cid, c["kind"], c["row"], c["col"], c["age"], c["timer"], c["hunger"]):
                h = self._add_u32(h, v)
        return h


def trace(seed, producers, consumers, turns):
    sim = Sim(seed)
    sim.populate(producers, consumers)
    hashes = [sim.state_hash()]
    for _ in range(turns):
        sim.step()
        hashes.append(sim.state_hash())
    return hashes


def fold(hashes):
    h = 14695981039346656037
    for v in hashes:
        h = Sim._add_u32(h, v & MASK32)
        h = Sim._add_u32(h, v >> 32)
    return h


def report(name, seed, p, c, turns, picks):
    t = trace(seed, p, c, turns)
    print(f"# {name}: seed={seed} producers={p} consumers={c} turns={turns}")
    for k in picks:
        print(f"trace[{k}] = 0x{t[k]:016x}")
    print(f"fold     = 0x{fold(t):016x}")


if __name__ == "__main__":
    # mt19937 self-check against the C++ standard's required 10000th output.
    mt = MT19937(5489)
    for _ in range(10000):
        v = mt.next_u32()
    assert v == 4123659995, v
    report("golden_hashes_seed_1_sparse", 1, 100, 30, 100, [0, 1, 10, 50, 100])
    report("golden_hashes_seed_12345_dense", 12345, 960, 960, 60, [0, 1, 10, 60])
