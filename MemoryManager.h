#include <stdio.h>
#include <vector>
#include <algorithm>
#include <functional>
#include <fcntl.h>    
#include <unistd.h>    
#include <string>   
#include <bitset>

struct mem {
	void * start;
	unsigned length;
};

class MemoryManager{
	private:
	  uint8_t* memory;
	  unsigned wordSize;
	  unsigned memorySize;
	  std::vector<mem> holes;
	  std::vector<mem> blocks;
	  std::function<int(int, void*)> allocator;

	public:
	  MemoryManager(unsigned, std::function<int(int, void*)>);
	  ~MemoryManager();
	  
	  void initialize(size_t);
	  void shutdown();
	  void* allocate(size_t);
	  void free(void*);
	  void setAllocator(std::function<int(int, void*)>);
	  int dumpMemoryMap(char*);
	  void* getList();
	  void* getBitmap();
	  unsigned getWordSize();
	  void* getMemoryStart();
	  unsigned getMemoryLimit();
};

int bestFit(int sizeInWords, void* list);
int worstFit(int sizeInWords, void* list);
