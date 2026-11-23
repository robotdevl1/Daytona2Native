// romdiff A B [stride] [win] [region]: for each window of B (win bytes, every
// win), is it anywhere in A (at stride alignment)? Coverage per region of B.
// Build: g++ -O2 -o build/romdiff tools/romdiff.cpp
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include <algorithm>
static std::vector<uint8_t> load(const char* p) {
  FILE* f = fopen(p, "rb"); std::vector<uint8_t> v;
  if (!f) { perror(p); exit(1); }
  fseek(f, 0, SEEK_END); v.resize(ftell(f)); fseek(f, 0, SEEK_SET);
  if (fread(v.data(), 1, v.size(), f) != v.size()) exit(1);
  fclose(f);
  return v;
}
static uint64_t h(const uint8_t* p, int n) {
  uint64_t x = 1469598103934665603ull;
  for (int i = 0; i < n; i++) { x ^= p[i]; x *= 1099511628211ull; }
  return x;
}
static bool blank(const uint8_t* p, int n) {
  for (int i = 1; i < n; i++)
    if (p[i] != p[0]) return false;
  return true;
}
int main(int argc, char** argv) {
  auto A = load(argv[1]); auto B = load(argv[2]);
  int stride = argc > 3 ? atoi(argv[3]) : 4;
  int win = argc > 4 ? atoi(argv[4]) : 64;
  size_t region = argc > 5 ? strtoul(argv[5], 0, 0) : 0x400000;
  std::vector<uint64_t> idx;
  idx.reserve(A.size() / stride);
  for (size_t i = 0; i + win <= A.size(); i += stride)
    if (!blank(&A[i], win)) idx.push_back(h(&A[i], win));
  std::sort(idx.begin(), idx.end());
  idx.erase(std::unique(idx.begin(), idx.end()), idx.end());
  size_t tot_nb = 0, tot_m = 0;
  for (size_t r = 0; r < B.size(); r += region) {
    size_t nb = 0, m = 0;
    for (size_t i = r; i + win <= std::min(B.size(), r + region); i += win) {
      if (blank(&B[i], win)) continue;
      nb++;
      // try alignments within the window so a shifted copy is found
      bool found = false;
      for (int s = 0; s < win && !found && i + s + win <= B.size(); s += stride)
        if (std::binary_search(idx.begin(), idx.end(), h(&B[i + s], win))) found = true;
      if (found) m++;
    }
    tot_nb += nb; tot_m += m;
    printf("%08zx: %6zu non-blank windows, %5.1f%% found\n", r, nb, nb ? 100.0 * m / nb : 0.0);
  }
  printf("total: %zu non-blank, %.1f%% found\n", tot_nb, tot_nb ? 100.0 * tot_m / tot_nb : 0.0);
}
