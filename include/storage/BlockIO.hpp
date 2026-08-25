//
//  BlockIO.hpp
//  PA2
//
//  Created by rick gessner on 2/27/23.
//

#ifndef BlockIO_hpp
#define BlockIO_hpp

#define DEFAULT_CACHE_CAPACITY 1000 

#include <stdio.h>
#include <iostream>
#include <fstream>
#include <variant>
#include <functional>
#include <cerrno>
#include "LinkedStorage.hpp" 
#include "misc/Errors.hpp"

namespace ECE141 {

  enum class BlockType : char {
    row_block='R',
    free_block='F',
    table_map_block = 'M',
    table_block = 'T',
    schema_block = 'S', // Maybe put Schema Block in Row Index Block? 
    //other types?
    unknown_block='U',
  };


  //a small header that describes the block...
  struct BlockHeader {
   
    BlockHeader(BlockType aType=BlockType::row_block)
      : type(aType), next(0) {}

    BlockHeader(const BlockHeader &aCopy) {
      *this=aCopy;
    }
        
    void empty() {
      type=BlockType::free_block;
    }
    
    BlockHeader& operator=(const BlockHeader &aCopy) {
      type=aCopy.type;
      next=aCopy.next;
      return *this;
    }
   
    BlockType    type;     //char version of block type
    uint32_t     next;
    //other properties?
  };

  const size_t kBlockSize = 1024;
  const size_t kPayloadSize = kBlockSize - sizeof(BlockHeader);
  
  //block .................
  class Block {
  public:
    Block(BlockType aType=BlockType::free_block);
    Block(const Block &aCopy);

    Block& operator=(const Block &aCopy);
   
	  //StatusResult write(std::ostream& aStream); // I don't know how to use blocks and streams together 

    BlockHeader   header;
    char          payload[kPayloadSize];
  };

  //------------------------------

  using BlockVisitor = std::function<bool(Block&, uint32_t)>;

   struct CreateFile {
    operator std::ios_base::openmode() {
      return std::ios::binary | std::ios::in | std::ios::out | std::ios::trunc;
    }
  }; //tags for db-open modes...
  struct OpenFile {
    operator std::ios_base::openmode() {
      return std::ios::binary | std::ios::in | std::ios::out;
    }
  };

  using AccessMode=std::variant<CreateFile, OpenFile>;

  class BlockAPI {
  public:
	  virtual               ~BlockAPI() {};
	  virtual size_t        getBlockCount() = 0;
	  virtual uint32_t      getBlockIndex() = 0;
	  virtual StatusResult  readBlock(uint32_t aBlockNumber, Block& aBlock) = 0;
	  virtual StatusResult  writeBlock(uint32_t aBlockNumber, Block& aBlock) = 0;
  };

  class BlockIO : public BlockAPI {
  public:

	  BlockIO(const std::string& aName, AccessMode aMode);

	  size_t                getBlockCount() override;
	  uint32_t              getBlockIndex() override;

	  virtual StatusResult  readBlock(uint32_t aBlockNumber, Block& aBlock) override;
	  virtual StatusResult  writeBlock(uint32_t aBlockNumber, Block& aBlock) override;

  protected:
	  std::fstream stream;
  };

  class LRUCachedBlockIO : public BlockIO {
  public:
	  template <typename... Args>
	  LRUCachedBlockIO(size_t aCapacity=DEFAULT_CACHE_CAPACITY, Args&&... args)
		  : BlockIO(std::forward<Args>(args)...),
      cache(aCapacity) {}

	  // Move to CPP but u get it
	  virtual StatusResult  readBlock(uint32_t aBlockNumber, Block& aBlock) override {
		  // Cache Hit
		  auto theBlock = cache.get(aBlockNumber);
		  if (theBlock.has_value()) {
			  aBlock = theBlock.value();
			  return StatusResult{Errors::noError};
		  } else {
			  // Cache Miss
              StatusResult theResult{BlockIO::readBlock(aBlockNumber, aBlock)};
              cache.put(aBlockNumber, aBlock);
			  return theResult;
		  }
	  }

	  virtual StatusResult  writeBlock(uint32_t aBlockNumber, Block& aBlock) override {
		cache.put(aBlockNumber, aBlock);
        return BlockIO::writeBlock(aBlockNumber, aBlock);
    }

  protected:
	  LinkedMap<uint32_t, Block> cache; 
  };
}

#endif /* BlockIO_hpp */