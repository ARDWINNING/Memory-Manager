#include "MemoryManager.h"
   

MemoryManager::MemoryManager(unsigned ws, std::function<int(int, void*)> alloc) 
	: wordSize(ws), allocator(alloc), memorySize(0), memory(nullptr) {}

MemoryManager::~MemoryManager()
{
	shutdown();
}

void MemoryManager::initialize(size_t sizeInWords)
{
	if(memorySize != 0)
	{
		shutdown();
	}
	memorySize = sizeInWords * wordSize;
	memory = new uint8_t[wordSize * sizeInWords];
	holes.push_back({memory, static_cast<unsigned>(sizeInWords)});
}

void MemoryManager::shutdown()
{
	delete[] memory;
	memory = nullptr;
	memorySize = 0;
	holes.clear();
	blocks.clear();
}

void* MemoryManager::allocate(size_t sizeInBytes)
{
	if (!memory)
	{
		return nullptr;
	}
	unsigned sizeInWords = (sizeInBytes % wordSize > 0)? 1 : 0;
	sizeInWords += (sizeInBytes - (sizeInBytes % wordSize)) / wordSize;

	void* ls = getList();
	int offset = allocator(sizeInWords, ls);
	delete[] static_cast<uint16_t*>(ls);
	if (offset == -1)
	{
		return nullptr;
	}
	uint8_t* address = memory + offset * wordSize; // rectify the offset to an addr

	for (auto iter = holes.begin(); iter != holes.end(); iter++)
	{
		if (iter->start == address)
		{
			if (iter->length == static_cast<unsigned>(sizeInWords))
			{
				holes.erase(iter);
			} else {
				iter->start = static_cast<void*>(static_cast<uint8_t*>(iter->start) + sizeInWords * wordSize);
				iter->length -= sizeInWords;
			}
			break;
		}
	}
	auto it = blocks.begin();
	while (it != blocks.end() && it->start < address) {
		++it;
	}
	blocks.insert(it, {address, static_cast<unsigned>(sizeInWords)});
	return address;
}

void MemoryManager::free(void* addr)
{
	unsigned len = 0;
	for (auto iter = blocks.begin(); iter != blocks.end(); iter++)
	{
		if (iter->start == addr)
		{
			len = iter->length;
			blocks.erase(iter);
			break;
		}
		
	}

	if (len == 0)
	{
		return;
	}

	
	auto it = holes.end();
	for (auto iter = holes.begin(); iter != holes.end(); ++iter) {
    	if (addr < iter->start) {
        	it = iter;
        	break;
    	}
	
	}
	it = holes.insert(it, {addr, len});

	if (it != holes.begin()) {
		auto prev = std::prev(it);
		uint8_t* prevEnd = static_cast<uint8_t*>(prev->start) + prev->length * wordSize;
		
		if (prevEnd == addr) {
			prev->length += len;
			holes.erase(it);
			it = prev; 
		}
	}

	auto next = std::next(it);
	if (next != holes.end()) {
		uint8_t* currEnd = static_cast<uint8_t*>(it->start) + it->length * wordSize;
		
		if (currEnd == next->start) {
			it->length += next->length;
			holes.erase(next);
		}
	}
	return;
}

void MemoryManager::setAllocator(std::function<int(int, void*)> alloc)
{
	allocator = alloc;
}

int MemoryManager::dumpMemoryMap(char* fileName)
{
    uint16_t* list = static_cast<uint16_t*>(getList());
    if (!list)
    {
        return -1;
    }

    int fd = open(fileName, O_RDWR | O_CREAT | O_TRUNC, 0777);
    
    std::string output;
    
    for (uint16_t i = 0; i < list[0]; i++) {
        uint16_t offset = list[1 + i*2];
        uint16_t length = list[1 + i*2 + 1];
        if (i > 0) output += " - ";
        output += "[" + std::to_string(offset) + ", " + std::to_string(length) + "]";
    }
    
    size_t written = write(fd, output.c_str(), output.length());
    close(fd);
    delete[] static_cast<uint16_t*>(list);
    
    return (written == static_cast<size_t>(output.length())) ? 0 : -1;
}

void* MemoryManager::getList()
{
	if (memorySize == 0)
	{
		return nullptr;
	}
	uint16_t* out = new uint16_t[1 + holes.size() * 2];
	out[0] = (static_cast<uint16_t>(holes.size()));
	int count = 1;
	for(auto iter = holes.begin(); iter != holes.end(); iter++)
	{
		uint16_t offset = (static_cast<uint8_t*>(iter->start) - memory) / wordSize;
	    out[count] = offset;
        out[count+1] = static_cast<uint16_t>(iter->length);	 
		count += 2;      
	}
	return out;
}

void* MemoryManager::getBitmap()
{
    uint16_t* ls = static_cast<uint16_t*>(getList());
    if (!ls) {
        return nullptr;
    }
	uint16_t len = ((memorySize / wordSize) % 8 > 0) ? 1 : 0;
	len += (memorySize / wordSize - ((memorySize / wordSize) % 8)) / 8;

    uint8_t* bitmap = new uint8_t[len + 2];

    bitmap[0] = static_cast<uint8_t>(len & 0xFF);
    bitmap[1] = static_cast<uint8_t>((len >> 8) & 0xFF);

	std::fill(bitmap + 2, bitmap + len + 2, 0x00);

	std::string out;
	uint16_t curroffset = 0;

	for (uint16_t i = 0; i < ls[0]; i++) {
		uint16_t offset = ls[1 + i*2];
		uint16_t length = ls[2 + i*2];

		while(offset != curroffset) {
			out += "1";
			curroffset++;
		}
		for(uint16_t j = 0; j < length; j++) {
			out += "0";
			curroffset++;
		}
	}
	
	for(uint8_t i = 0; i < (memorySize / wordSize) % 8; i++) {
		out += "0";
	}

	for(uint16_t i = 0; i < out.length() / 8; i++) {
		std::string temp = out.substr(i*8, 8);
		std::reverse(temp.begin(), temp.end());
		std::bitset<8> byte(temp);
		bitmap[i + 2] = static_cast<uint8_t>(byte.to_ulong());
	}
		
    delete[] static_cast<uint16_t*>(ls);
    return bitmap;
}

unsigned MemoryManager::getWordSize()
{
	return wordSize;
}

void* MemoryManager::getMemoryStart()
{
	return memory;
}

unsigned MemoryManager::getMemoryLimit()
{
	return memorySize;
}

int bestFit(int sizeInWords, void* list) {
    
    uint16_t* holeList = static_cast<uint16_t*>(list);
    int bestOffset = -1;
    uint16_t bestFit = UINT16_MAX;

    for (uint16_t i = 0; i < holeList[0]; i++) {
        uint16_t offset = holeList[1 + i*2];
        uint16_t size = holeList[2 + i*2];
        
        if (size >= sizeInWords && size < bestFit) {
            bestFit = size;
            bestOffset = offset;
        }
    }
    return bestOffset;
}

int worstFit(int sizeInWords, void* list) {
    
    uint16_t* holeList = static_cast<uint16_t*>(list);
    int bestOffset = -1;
    uint16_t bestFit = 0;

    for (uint16_t i = 0; i < holeList[0]; i++) {
        uint16_t offset = holeList[1 + i*2];
        uint16_t size = holeList[2 + i*2];
        
        if (size >= sizeInWords && size > bestFit) {
            bestFit = size;
            bestOffset = offset;
        }
    }
    return bestOffset;
}



