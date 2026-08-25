//
//  BlockIO.cpp
//  PA2
//
//  Created by rick gessner on 2/27/23.
//

#include <cstring>
#include "storage/BlockIO.hpp"
#include "misc/Config.hpp"

namespace ECE141 {

  Block::Block(BlockType aType) {}

  Block::Block(const Block &aCopy) {
    *this=aCopy;
  }

  Block& Block::operator=(const Block &aCopy) {
    std::memcpy(payload, aCopy.payload, kPayloadSize);
    header=aCopy.header;
    return *this;
  }

  /*    // Commented if we want to use streams
  StatusResult Block::write(std::ostream &aStream) {
    return StatusResult{Errors::noError};
  }*/

  //---------------------------------------------------

  struct modeToInt {
    std::ios::openmode operator()(CreateFile &aVal) {return aVal;}
    std::ios::openmode operator()(OpenFile &aVal) {return aVal;}
  }; 

  BlockIO::BlockIO(const std::string &aName, AccessMode aMode) {
    std::string thePath = Config::getDBPath(aName);
    auto theMode=std::visit(modeToInt(), aMode);
    stream.clear(); // Clear flag just-in-case...
    stream.open(thePath.c_str(), theMode); //force truncate if...
	  if (!stream) { // DEBUG 
		  std::cerr << "Change your config!!! Error opening file:  " << std::strerror(errno) << std::endl;
	  }
    stream.close();
    stream.open(thePath.c_str(), theMode);   
  }

  // USE: write data a given block (after seek) ---------------------------------------
  StatusResult BlockIO::writeBlock(uint32_t aBlockIndex, Block &aBlock) {
	  if (aBlockIndex > getBlockCount()) return StatusResult{Errors::seekError};
	  stream.clear();
	  stream.seekg(static_cast<std::streamoff>(aBlockIndex * kBlockSize));
	  stream.write(reinterpret_cast<const char*>(&aBlock), kBlockSize);
	  stream.flush();
	  if (!stream) return StatusResult{Errors::writeError};
    return StatusResult{Errors::noError};
  }

  // USE: read data a given block (after seek) ---------------------------------------
  StatusResult BlockIO::readBlock(uint32_t aBlockIndex, Block &aBlock) {
	  if (aBlockIndex >= getBlockCount()) return StatusResult{Errors::seekError};
	  stream.clear();
	  stream.seekp(static_cast<std::streamoff>(aBlockIndex * kBlockSize));
	  stream.read(reinterpret_cast<char*>(&aBlock), kBlockSize);
	  if (!stream) return StatusResult{Errors::readError};
	  return StatusResult{Errors::noError};

  }

  // USE: count blocks in file ---------------------------------------
  size_t BlockIO::getBlockCount()  {
	  if (stream.fail()) {
		  std::cerr << "Error: ";
		  if (stream.eof()) {
			  std::cerr << "End of File reached unexpectedly." << std::endl;
		  }
		  if (stream.bad()) {
			  std::cerr << "Read/write error on i/o operation." << std::endl;
		  }
		  if (stream.fail()) {
			  std::cerr << "Logical error on i/o operation." << std::endl;
		  }
	  }
	  stream.clear(); //just in case
	  stream.seekg(0, std::ios::end);
	  return static_cast<size_t>(stream.tellg() / kBlockSize);
  }

  uint32_t BlockIO::getBlockIndex() {
	  if (!stream.is_open()) return 0;
	  return (uint32_t)stream.tellg() / kBlockSize;
  }

}
