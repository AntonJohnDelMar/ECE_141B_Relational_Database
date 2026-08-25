#ifndef Executable_hpp
#define Executable_hpp

#include <iostream>
#include <memory>
#include <vector>
#include <optional>
#include <functional>
#include <iomanip>
#include <string> 
#include <sstream>
#include <variant>
#include <type_traits>
#include "parser/Command.hpp"
#include "view/View.hpp" 
#include "misc/Timer.hpp"

namespace ECE141 {
	class AppController; // Forward Declare
	struct CommandExecutable; // Forward declare
  struct BasicCommand;

	using Executable = std::shared_ptr<CommandExecutable>;

	// Base class to allow CRTP with runtime polymorphism
	struct CommandExecutable : public std::enable_shared_from_this<CommandExecutable> {
		virtual ~CommandExecutable()=default;
		virtual StatusResult execute(View& aView)=0;
		virtual StatusResult parse(Command& aCommand, Executable& anExecutable)=0;
		virtual void setNext(Executable nextNode) {
        next = nextNode;
    }
	protected:
		std::shared_ptr<CommandExecutable> getSharedFromThis() {return shared_from_this();}
		std::optional<Executable> next{std::nullopt};
	};

	// CRTP class to allow flexiblity and chaining commands together
	template<typename Derived>
	struct CommandExecutableCRTP : public CommandExecutable {
		CommandExecutableCRTP(AppController& anAppController, Command* aCommand=nullptr) :
													appController{anAppController}, command{aCommand} {}

		StatusResult execute(View& aView) override {			timer = Timer{};
			StatusResult theResult{static_cast<Derived*>(this)->doExecute(aView)};
			//if constexpr (std::is_same<Derived, SpecialDerived>::value) // this work?
			if (!std::is_same<Derived, BasicCommand>::value && theResult) aView << timeElapsed() << "\n";
			return theResult;
		}

		StatusResult parse(Command& aCommand, Executable& anExecutable) override {
			command = &aCommand;
			command->setPos(0);
			static_cast<Derived*>(this)->reset();
			StatusResult theResult{static_cast<Derived*>(this)->doParse()};
			if (theResult || command->pos() >= NUMBER_OF_TOKENS_TO_DISAMBIGUATE_COMMAND) {
				anExecutable = getSharedFromThis(); 
				return theResult;
			}
			if (next.has_value()) return next.value()->parse(aCommand, anExecutable);
			return Errors::unknownIdentifier;
		}

		virtual void reset() {}
	protected:
		AppController& appController;
		Command* command;
	private:
		std::string timeElapsed() {
			std::stringstream theStream;
			theStream << "(" << std::fixed << std::setprecision(6) << timer.elapsed() << " sec)";
			return theStream.str();
		}
		Timer timer;
		static const int NUMBER_OF_TOKENS_TO_DISAMBIGUATE_COMMAND{2};
		//QueryConditions query;
	};

	// Utility Function to make Chain of Responsibility
	template<typename First, typename... Rest>
	std::shared_ptr<First> make_chain(std::shared_ptr<First> first, std::shared_ptr<Rest>... rest) {
    std::shared_ptr<CommandExecutable> current = first;
    ((current->setNext(rest), current = rest), ...);
    return first;
	}
}
#endif /* Executable_hpp */