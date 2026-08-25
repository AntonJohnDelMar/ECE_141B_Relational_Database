//
//  FolderReader.hpp
//  Database5
//
//  Created by rick gessner on 4/4/20.
//  Copyright © 2020 rick gessner. All rights reserved.
//

#ifndef FolderReader_h
#define FolderReader_h

#include <string>
#include <filesystem>
#include <fstream>

namespace ECE141 {
  
  using FileVisitor = std::function<bool(const std::string&)>;
  
  class FolderReader {
  public:
            FolderReader(const char *aPath) : path(aPath) {}
    virtual ~FolderReader() {}
    
    virtual bool exists(const std::string &aFilename) {
      std::ifstream theStream(aFilename);
      return !theStream ? false : true;
    }
    
    std::string path;

    virtual void each(const std::string &anExt,
                      const FileVisitor &aVisitor) const {
      bool theResult{true};
	    if (std::filesystem::exists(path) && std::filesystem::is_directory(path)) {
		    for (const auto& theFile : std::filesystem::directory_iterator(path)) {
	        if (theFile.path().extension().string() == anExt) {
            if (!aVisitor(theFile.path().filename().string())) break;
	        }
        }
      }
    }
  };
  
}

#endif /* FolderReader_h */
