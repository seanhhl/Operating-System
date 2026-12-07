#include <sys/time.h>  // for gettimeofday

#include <cstdint>  // for uint64_t
#include <cstdio>   // for fscanf, fopen
#include <iostream>
#include <vector>

// 定義單次記憶體存取的結構
struct Trace {
  char op;           // 'R' or 'W' [cite: 13]
  uint64_t pageNum;  // 儲存已經轉換過的 Page Number，節省重複計算時間
};

class MemorySimulator {
 private:
  std::vector<Trace> accessList;  // 這是作業要求的 Memory Buffer

 public:
  // 讀取 Trace 檔案並存入 Buffer
  bool loadTraceFile(const char* filename) {
    FILE* fp = fopen(filename, "r");
    if (!fp) {
      std::cerr << "Error: Cannot open file " << filename << std::endl;
      return false;
    }

    // 預估檔案大小以加速 vector 配置 (避免多次 realloc)
    // 假設 trace 數量很大，先 reserve 一個基底，例如 1000 萬
    accessList.reserve(10000000);

    char type;
    uint64_t addr;
    // 讀取格式: R/W (char) 接著是 hex address (64-bit) [cite: 11, 12]
    while (fscanf(fp, " %c %lx", &type, &addr) == 2) {
      Trace t;
      t.op = type;

      // 作業要求: Cache unit = 4KB (2^12) [cite: 17]
      // 在讀取時直接轉換成 Page Number (右移 12 bit)
      t.pageNum = addr >> 12;

      accessList.push_back(t);
    }

    fclose(fp);
    std::cout << "Trace loaded. Total references: " << accessList.size()
              << std::endl;
    return true;
  }

  // 取得 Buffer 的參照，供演算法使用
  const std::vector<Trace>& getAccessList() const { return accessList; }

  // 這裡可以加入 runLRU 和 runCFLRU 的呼叫介面
};

int main(int argc, char* argv[]) {
  // 作業要求: 檔名透過參數傳入，不可寫死
  if (argc < 2) {
    std::cerr << "Usage: " << argv[0] << " <trace_file>" << std::endl;
    return 1;
  }

  MemorySimulator sim;

  // 1. Read trace file to buffer [cite: 161]
  // 使用 gettimeofday 計算讀檔時間 (非必要，但可參考)
  struct timeval start, end;
  gettimeofday(&start, NULL);

  if (!sim.loadTraceFile(argv[1])) {
    return 1;
  }

  gettimeofday(&end, NULL);
  double elapsed =
      (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.0;
  std::cout << "File reading time: " << elapsed << " sec" << std::endl;

  // 取得處理好的資料
  const std::vector<Trace>& traces = sim.getAccessList();

  // 2. 接下來你可以在這裡實作 LRU 和 CFLRU 的迴圈
  // int frames[] = {4096, 8192, 16384, 32768, 65536}; [cite: 163]
  // for (int frameSize : frames) { ... }

  return 0;
}