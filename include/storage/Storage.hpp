//
//  Storage.hpp
//  PA2
//
//  Created by rick gessner on 2/27/23.
//

#ifndef Storage_hpp
#define Storage_hpp

#include <string>
#include <fstream>
#include <iostream>
#include <deque>
#include <vector>
#include <stack>
#include <optional>
#include <functional>
#include "BlockIO.hpp"
#include "misc/Errors.hpp" 
#include "database/Schema.hpp"
#include "database/Attribute.hpp"
#include "Chunker.hpp" 
#include <map>

namespace ECE141 {
  const int32_t kNewBlock=-1; 

  using BlockList = std::deque<uint32_t>;

  // Helper class instead of holds alternative
  template<class... Ts> struct overloaded : Ts... { using Ts::operator()...; };
  template<class... Ts> overloaded(Ts...)->overloaded<Ts...>;

  // USE: Our storage manager class...
  class Storage {
  public:
    Storage(const std::string& aName, AccessMode aMode);
    ~Storage();
    
    // Block API Methods
    size_t getBlockCount() { return blockIO.getBlockCount(); }
	  uint32_t getBlockIndex() { return blockIO.getBlockIndex(); }
	  StatusResult readBlock(uint32_t aBlockNumber, Block& aBlock) { return blockIO.readBlock(aBlockNumber, aBlock); }
	  StatusResult writeBlock(uint32_t aBlockNumber, Block& aBlock) { return blockIO.writeBlock(aBlockNumber, aBlock); }

    bool each(BlockVisitor aVisitor);
    bool getFreeBlocks(uint32_t aCount, std::vector<int>& aList);
    bool freeBlock(uint32_t aBlockIndex);

    bool saveTableMap(Block& aBlock);
    bool loadTableMap(const Block& aBlock);

	  bool saveTable(const std::map<uint32_t, uint32_t>& aRowIndexMap, const uint32_t aSchemaPos, const uint32_t aStartBlock);
	  bool loadTable(std::map<uint32_t, uint32_t>& aRowIndexMap, uint32_t& aSchemaPos, const uint32_t aStartBlock);

    bool saveSchema(const Schema& aSchema, Block& aBlock);
    bool loadSchema(Schema& aSchema, const Block& aBlock);

    bool saveRow(const Row& aRow, const Schema& aSchema, Block& aBlock);
    bool loadRow(Row& aRow, const Schema& aSchema, const Block& aBlock);

	std::map<std::string, uint32_t> tableMap;
    BlockIO blockIO; // Block API doesn't work
    const std::string& databaseName;
    friend class Database;
  };

}
#endif /* Storage_hpp */