import sys
from functools import lru_cache

def solve(n, edges):
    adj = [0]*n
    for a,b in edges:
        adj[a] |= 1<<b
        adj[b] |= 1<<a
    full = (1<<n)-1
    @lru_cache(maxsize=None)
    def V(mask, turn):
        # start of a round: spreading phase, then selection phase
        s = mask
        m = mask
        while m:
            b = m & -m
            v = b.bit_length()-1
            s |= adj[v]
            m ^= b
        if s == full:
            return 1
        # selection phase
        best = None
        un = full & ~s
        while un:
            b = un & -un
            v = b.bit_length()-1
            m2 = s | b
            if m2 == full:
                val = 1
            else:
                val = 1 + V(m2, 1-turn)
            if best is None:
                best = val
            elif turn == 0:  # Burner minimizes
                if val < best: best = val
            else:            # Staller maximizes
                if val > best: best = val
            un ^= b
        return best
    return V(0,0), V(0,1)

def path(n):
    return [(i,i+1) for i in range(n-1)]

def star(n):
    return [(0,i) for i in range(1,n)]

def cycle(n):
    return [(i,(i+1)%n) for i in range(n)]

if __name__ == "__main__":
    print("Path P_n: n, b_g, b_g'")
    for n in range(1, 13):
        print(n, *solve(n, path(n)))
    print("Star K_{1,n-1}: n, b_g, b_g'")
    for n in range(2, 11):
        print(n, *solve(n, star(n)))
    print("Cycle C_n: n, b_g, b_g'")
    for n in range(3, 12):
        print(n, *solve(n, cycle(n)))
