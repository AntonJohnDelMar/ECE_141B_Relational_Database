#ifndef Chunker_hpp
#define Chunker_hpp

#include "storage/BlockIO.hpp"
#include "misc/Config.hpp"

namespace ECE141 {

	struct Chunker {
		Chunker(std::istream& anInput) : input(anInput) {}

		size_t getSize() const {
			input.seekg(0, std::ios::end); //end of the stream
			return input.tellg();
		}

		size_t chunkCount() const { //how many chunks for given stream?
			auto theSize = getSize();
			return (theSize / kPayloadSize) + (theSize % kPayloadSize ? 1 : 0);
		}

		bool each(BlockVisitor aCallback) {
			size_t theLen{getSize()};
			input.seekg(0, std::ios::beg); //point to start of input...
			Block theBlock;
			uint32_t  theIndex{0};
			while (theLen) {
				size_t theDelta = std::min(kPayloadSize, theLen);
				theLen -= theDelta;
				input.read(theBlock.payload, theDelta);
				aCallback(theBlock, theIndex++);
			}
			return true;
		}

	protected:
		std::istream& input;
	};

};
#endif /* Chunker_hpp */