//
//  Storage.cpp
//  PA2
//
//  Created by rick gessner on 2/27/23.
//


#include <sstream>
#include <cmath>
#include <cstdlib>
#include <optional>
#include <cstring>
#include <string> 
#include <iostream>
#include <algorithm>
#include "storage/Storage.hpp"
#include "misc/Config.hpp"


namespace ECE141 {
  
  // USE: ctor ---------------------------------------
	
  Storage::Storage(const std::string &aName, AccessMode aMode)
        : databaseName{aName}, blockIO{BlockIO{aName, aMode}} {
    Block theTOC{BlockType::table_map_block};
		std::visit(overloaded{
			[&](CreateFile& aCreateFile) {
				saveTableMap(theTOC);
				writeBlock(0, theTOC);
			},
			[&](OpenFile& anOpenFile) {
			  readBlock(0, theTOC);
			  loadTableMap(theTOC);
			}}, aMode);

		if (Config::useCache(CacheType::block)) {
			blockIO = LRUCachedBlockIO{Config::getCacheSize(CacheType::block), aName, aMode};
		}
  }

  // USE: dtor ---------------------------------------
  Storage::~Storage() {
    Block theTOC{BlockType::table_map_block};
		saveTableMap(theTOC);
		writeBlock(0, theTOC);

  }

  bool Storage::freeBlock(uint32_t aBlockIndex) {
	  Block theBlock{BlockType::free_block};
	  return writeBlock(aBlockIndex, theBlock);
  }

  bool Storage::each(BlockVisitor aVisitor) {
	  size_t   theCount{getBlockCount()};
		uint32_t i{0};
	  bool     more = theCount;
	  Block    theBlock;
	  while (more && theCount > i) {
		  readBlock(i, theBlock);
		  more = aVisitor(theBlock, i++);
	  }
	  return more;
  }

	//get N free blocks (may be 'unoccupied' or appended block #'s)
  bool Storage::getFreeBlocks(uint32_t aCount, std::vector<int>& aList) {
		each([&](Block& aBlock, uint32_t aPos) {
			if (aBlock.header.type == BlockType::free_block) {
				aList.push_back(aPos);
			}
			return (aList.size() == aCount); //quit once we have aCount items...
		});
    uint32_t theBCount = getBlockCount();
    while (aList.size() < aCount) {
        aList.push_back(theBCount++);
    }
    aList.push_back(0);
		return true; //lacks error handling
  } 

  // lacks error checking
  bool Storage::saveTableMap(Block& aBlock) { 
	  aBlock = Block{};
	  aBlock.header.type = BlockType::table_map_block;
	  std::ostringstream theOut;
	  theOut << tableMap.size();
	  for (auto [theTableName, thePos] : tableMap) {
		  theOut << theTableName << " " << thePos << " ";
	  }
	  std::memcpy(aBlock.payload, theOut.str().c_str(), theOut.str().size());
	  return true;
  }

  // lacks error checking
  bool Storage::loadTableMap(const Block& aBlock) {
	  std::istringstream theIn(aBlock.payload);
	  std::string theStr;
	  uint32_t theCount{0}, thePos{0};
	  theIn >> theCount;
	  for (uint32_t i = 0; i < theCount; ++i) {
		  theIn >> theStr >> thePos;
		  tableMap[theStr] = thePos;
	  }
	  return true;
  }

  // lacks error checking
  bool Storage::saveTable(const std::map<uint32_t, uint32_t>& aRowIndexMap, const uint32_t aSchemaPos, const uint32_t aStartBlock) {
	  // Store Rowmap into string stream
	  std::stringstream theOut;
	  theOut << aSchemaPos << " " << static_cast<uint32_t>(aRowIndexMap.size()) << " ";
	  for (const auto& [thePrimaryKey, theRowBlockIndex] : aRowIndexMap) {
		  theOut << thePrimaryKey << " " << theRowBlockIndex << " ";
	  }

	  // Store string stream into blocks
	  Chunker theChunker(theOut);
	  std::vector<int> thePlaces;
	  thePlaces.push_back(aStartBlock);
	  getFreeBlocks(static_cast<uint32_t>(theChunker.chunkCount()), thePlaces); //placement
		theChunker.each([&](Block& aBlockToStore, uint32_t anItr) {
		  aBlockToStore.header.type = BlockType::table_block;
		  aBlockToStore.header.next = thePlaces[anItr + 1];
		  writeBlock(thePlaces[anItr], aBlockToStore);
			return true;
		});
	  return true;
  }

  // lacks error checking
  bool Storage::loadTable(std::map<uint32_t, uint32_t>& aRowIndexMap, uint32_t& aSchemaPos, const uint32_t aStartBlock) {
	  aRowIndexMap.clear();
	  
	  // Store payloads into string stream  
	  std::stringstream theIn;
	  Block theBlock;
		uint32_t theTemp;
	  readBlock(aStartBlock, theBlock);
		// Maybe do some sort of caching of tables;
		// Right now, reset table each time 
		// theUnchunker{} // Possible Refactoring
	  do {
		  theIn.write(theBlock.payload, kPayloadSize);
			theTemp = theBlock.header.next;
		  readBlock(theBlock.header.next, theBlock);
	  } while (theTemp != 0);

	  //std::cout << "\n~~~~~~~~~~~~~~[The In] ~~~~~~~~~~~~~~~~~~~~~~\n" << theIn.str() << "\n~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n"; // DEBUG

	  // Build Row map using payloads
	  uint32_t theCount{0}, theBlockIndex{0};
	  theIn >> aSchemaPos;
	  theIn >> theCount;

	  for (uint32_t i = 0; i < theCount; ++i) {
		  uint32_t thePrimaryKey, theRowBlockIndex;
		  theIn >> thePrimaryKey >> theRowBlockIndex;
		  aRowIndexMap.insert({thePrimaryKey, theRowBlockIndex});
	  }
	  return true;
  }

  // lacks error checking
  bool Storage::saveSchema(const Schema& aSchema, Block& aBlock) {
	  aBlock = Block{};
	  aBlock.header.type = BlockType::schema_block;
	  std::ostringstream theOut;
	  theOut << static_cast<uint32_t>(aSchema.getAttributeCount()) << " ";
		for (Attribute theAttribute : aSchema.attributes) {
			theOut << theAttribute.name << " ";
			theOut << static_cast<char>(theAttribute.type) << " ";
			theOut << theAttribute.nullable << " ";
			theOut << theAttribute.primary_key << " ";
			theOut << theAttribute.auto_increment << " ";
			theOut << theAttribute.field_length << " ";
			theOut << theAttribute.default_val << " ";
		}
		theOut << aSchema.auto_increment_map.size();
		for (const auto& [theColumn, theIncrement] : aSchema.auto_increment_map) {
			theOut << theColumn << " " << theIncrement << " "; 
		}
	  std::memcpy(aBlock.payload, theOut.str().c_str(), theOut.str().size());
	  return true;
  }

  // lacks error checking
  bool Storage::loadSchema(Schema& aSchema, const Block& aBlock) {
	  std::istringstream theIn(aBlock.payload);
	  std::string theStr;
	  uint32_t theCount{0};
	  theIn >> theCount;
	  for (uint32_t i = 0; i < theCount; ++i) {
		  Attribute theAttribute;
		  theIn >> theAttribute.name;
		  char theTemp;
		  theIn >> theTemp;
		  theAttribute.type = static_cast<DataTypes>(theTemp);
		  theIn >> theAttribute.nullable;
		  theIn >> theAttribute.primary_key;
		  theIn >> theAttribute.auto_increment;
		  theIn >> theAttribute.field_length;
		  theIn >> theAttribute.default_val;
		  aSchema.addAttribute(theAttribute);
	  }
	  uint32_t theAutoIncCount, theIncrement;
	  std::string theColumn;
	  theIn >> theAutoIncCount;
	  for (uint32_t i=0; i < theAutoIncCount; i++) {
		  theIn >> theColumn >> theIncrement;
		  aSchema.auto_increment_map.insert({theColumn, theIncrement});
	  }
	  return true;
  }
	
  std::map<uint32_t, uint32_t> RowMap;

  const std::string replaceSpacesWithEscape(std::string str) {
	std::string result;
	for (char c : str) {
		if (c == ' ') {
			result += "/s"; 
		}
		else {
			result += c;     
		}
	}
	return result;  
}

	const std::string replaceEscapeWithSpaces(std::string str) {
		std::string result;
		size_t i = 0;
		while (i < str.size()) {
			if (i + 1 < str.size() && str[i] == '/' && str[i + 1] == 's') {
				result += ' ';
				i += 2;
			}
			else {
				result += str[i];
				i++;
			}
		}
		return result;
	}

  bool Storage::saveRow(const Row& aRow, const Schema& aSchema, Block& aBlock) {
	  aBlock = Block{};
	  aBlock.header.type = BlockType::row_block;
	  std::ostringstream theOut;
	  theOut << aSchema.attributes.size() << " ";
		for (const Attribute& theAttribute : aSchema.attributes) { // Aurthur C.
			theOut << replaceSpacesWithEscape((valueToString(aRow.getValue(theAttribute.name)))) << " "; // encode to "Aurthur/sC."
		}
	  std::memcpy(aBlock.payload, theOut.str().c_str(), theOut.str().size());
	  return true;
  }

  bool Storage::loadRow(Row& aRow, const Schema& aSchema, const Block& aBlock) {
	  aRow = Row{};
	  std::istringstream theIn(aBlock.payload);  
	  uint32_t theCount{0};
	  theIn >> theCount;
	  for (uint32_t i{0}; i < theCount; i++) {
		  std::string theStoredValue;
		  theIn >> theStoredValue;
			std::string theValueToConvert{replaceEscapeWithSpaces(theStoredValue)};
			aSchema.attributes[i].type;
			Value theValue;
			stringToValue(aSchema.attributes[i].type, theValueToConvert, theValue); 
		  aRow.set(aSchema.name, aSchema.attributes[i].name, theValue);
	  }
	  return true;
  };

}