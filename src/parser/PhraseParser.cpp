#include "parser/PhraseParser.hpp"

namespace ECE141 {

	PhraseParser::PhraseParser(Command* aCommand)
		: command(aCommand), optionalMultipleFlag{false}, optionalErrorFlag{false} {}

	void PhraseParser::setCommand(Command* aCommand) {
		command = aCommand;
	}

	PhraseParser& PhraseParser::operator=(const PhraseParser& aRHS) {
		if (this != &aRHS) {
			this->command = aRHS.command;
			this->phrases = aRHS.phrases;
			this->optionalMultipleFlag = aRHS.optionalMultipleFlag;
		}
		return *this;
	}

	PhraseParser PhraseParser::newPhrase(Command* aCommand) {
		return PhraseParser(aCommand);
	}

	PhraseParser& PhraseParser::expressionParser(std::function<void(Expression)> aCallback) {
		phrases.emplace_back([aCallback, this]() {
			StatusResult theResult{Errors::noError};
			Expression theExpression{parseExpression(theResult)};
			if (theResult) aCallback(theExpression);
			command->setPos(command->pos() + 1);
			return theResult;
			});
		return *this;
	}

	PhraseParser& PhraseParser::parser(PhraseParser& aPhraseParser) {
		phrases.emplace_back([&aPhraseParser, this]() {
			return aPhraseParser.parse();
			});
		return *this;
	}

	// @@'s = when to recurse
	// WHERE NOT @@ ( @@ NOT @@ age NOT 3 AND @@ zip > 20000 @@ ) @@ OR @@ ( @@ id = 3 AND @@ first_name = 'John' @@ ) @@
	Expression PhraseParser::parseExpression(StatusResult& theResult) {
		Expression expr;
		if (command->current().op == Operators::not_op) {
			Operators op = command->current().op;
			if (!command->next()) {theResult = Errors::invalidExpression; return expr;}
			expr.op = op;
			expr.rhs = std::make_shared<Expression>(parseExpression(theResult));
			return expr;
		}
		else if (command->current().pu == Punctuations::leftparentheses_pu) {
			if (!command->next()) {theResult = Errors::invalidExpression; return expr;} // Skip '('
			expr = parseExpression(theResult);
			if (command->current().pu != Punctuations::rightparentheses_pu) {theResult = Errors::punctuationExpected; return expr;}
			if (!command->next()) {theResult = Errors::invalidExpression; return expr;} // Skip ')'
			return expr;
		}
		else {
			if ((command->pos() + 1 < command->size()) && command->peek().op == Operators::dot_op) {
				expr.lhs = DataProvider{command->peek(2).data, TokenType::function, command->current().data};
				if (!command->next(2)) {theResult = Errors::invalidExpression; return expr;}
			}
			else {
				expr.lhs = DataProvider{command->current().data, command->current().type};
			}
			if (!command->next()) return expr;
			if (command->more() && checkOperator(command->current().op)) {
				expr.op = command->current().op;
				if (!command->next()) {theResult = Errors::invalidExpression; return expr;}
				if ((command->pos() + 1 < command->size()) && command->peek().op == Operators::dot_op) {
					expr.rhs = DataProvider{command->peek(2).data, TokenType::function, command->current().data};
					if (!command->next(2)) {theResult = Errors::invalidExpression; return expr;}
				}
				else {
					expr.rhs = DataProvider{command->current().data, command->current().type};
				}
			}
			else {
				theResult = Errors::operatorExpected;
				return expr;
			}
			while (command->more() && checkLogical(command->current().op)) {
				Operators op = command->current().op;
				if (!command->next()) {theResult = Errors::invalidExpression; return expr;}
				Expression higherLevelExpr;
				higherLevelExpr.lhs = std::make_shared<Expression>(expr);
				higherLevelExpr.op = op;
				higherLevelExpr.rhs = std::make_shared<Expression>(parseExpression(theResult));
				expr = higherLevelExpr;
			}
			return expr;
		}
	}

	PhraseParser& PhraseParser::phraseMap(const PhraseMap& aPhraseMap, std::function<void(PhraseType)> aCallback) {
		phrases.emplace_back([aPhraseMap, aCallback, this]() {
			// Do regular phrase parsing
			PhraseType thePhraseType = matchPhrase(aPhraseMap);
			if (thePhraseType != PhraseType::unknown) {
				aCallback(thePhraseType);
				return Errors::noError;
			}
			return Errors::unknownType;
		}, false);
		return *this;
	}

	// This continuously runs the parsers in the parser map until no more commands are found
	PhraseParser& PhraseParser::parserChain(std::vector<PhraseParser>& aParserList, const size_t aLimit) {
		phrases.emplace_back([&aParserList, aLimit, this]() {
			optionalErrorFlag = true;
			StatusResult theResult{Errors::noError};
			for (size_t i = 0; i < aParserList.size(); i++) {
				auto& theParser{aParserList[i]};
				size_t thePos{command->pos()};
				theResult = theParser.parse(); // Parse selected phrase parser
				if (!theResult && (command->pos() - thePos) < aLimit) {
					command->setPos(thePos);
				}
				else {
					aParserList.erase(aParserList.begin() + i); // Remove from Chain once found
					return theResult;
				}
			}
			return StatusResult{Errors::invalidArguments};
		}, false);
		return *this;
	}


	PhraseParser& PhraseParser::optionalMultiple() {
		phrases.emplace_back([this]() {
			optionalMultipleFlag = true;
			return Errors::noError;
		}, false);
		return *this;
	}

	PhraseParser& PhraseParser::callback(std::function<StatusResult()> aCallback) {
		phrases.emplace_back(aCallback, false);
		return *this;
	}

	PhraseParser& PhraseParser::keyword(Keywords aKeyword) {
		phrases.emplace_back([aKeyword, this]() {
			if (command->current().keyword != aKeyword) return Errors::unexpectedKeyword;
			command->next();
			return Errors::noError;
			});
		return *this;
	}

	PhraseParser& PhraseParser::operator_(Operators aOP) {
		phrases.emplace_back([aOP, this]() {
			if (command->current().op != aOP) return Errors::unexpectedOperator;
			command->next();
			return Errors::noError;
    });
		return *this;
	}

	PhraseParser& PhraseParser::punctuation(Punctuations aPunctuation) {
		phrases.emplace_back([aPunctuation, this]() {
			if (command->current().pu != aPunctuation) return Errors::syntaxError;
			command->next();
			return Errors::noError;
		});
		return *this;
	}

	PhraseParser& PhraseParser::word(std::string& output) {
		phrases.emplace_back([&output, this]() {
			output = command->current().data;
			command->next();
			return Errors::noError;
		});
		return *this;
	}

	PhraseParser& PhraseParser::identifier(std::string& output, bool isTable) {
		phrases.emplace_back([&output, isTable, this]() {
			output = command->current().data;
			if (!isValidIdentifier(output)) {
				if (isTable) return Errors::invalidTableName;
				return Errors::illegalIdentifier;
			}
			command->next();
			return Errors::noError;
		});
		return *this;
	}

	PhraseParser& PhraseParser::number(std::string& output) {
		phrases.emplace_back([&output, this]() {
			output = command->current().data;
			if (!isValidNumber(output)) {
				return Errors::syntaxError;
			}
			command->next();
			return Errors::noError;
		});
		return *this;
	}

	PhraseParser& PhraseParser::commaSeparatedParsers(PhraseParser& aPhraseParser) {
		phrases.emplace_back([&aPhraseParser, this]() {
			StatusResult theResult = aPhraseParser.parse();
			while (theResult && command->more() && command->current().pu == Punctuations::comma_pu) {
				command->next();  // move past the comma
				theResult = aPhraseParser.parse();  // parse the next segment
			}
			return theResult;
		});
		return *this;
	}

	// TODO: Check if there is a next token!!! 
	PhraseParser& PhraseParser::commaSeparatedWords(std::vector<std::string>& output) {
		phrases.emplace_back([&output, this]() {
			output.push_back(command->current().data);
			command->next();
			while (command->more() && command->current().pu == Punctuations::comma_pu) {
				command->next();
				output.push_back(command->current().data);
				command->next();
			}
			return Errors::noError;
		});
		return *this;
	}

	PhraseParser& PhraseParser::commaSeparatedSets(Set& aSet) {
		phrases.emplace_back([&aSet, this]() {
			std::string theColName;
			DataProvider theData;
			aSet = std::map<std::string, DataProvider>{};

			// Need to handle data validation
			theColName = command->current().data;

			if (!command->next()) {return Errors::syntaxError;}
			if (command->current().op != Operators::equal_op) return Errors::operatorExpected;
			if (!command->next()) {return Errors::syntaxError;}

			theData.ttype = command->current().type;
			theData.data = command->current().data;

			aSet.value().insert(std::pair<std::string, DataProvider>(theColName, theData));

			command->next();

			while (command->current().pu == Punctuations::comma_pu) {
				if (!command->next()) {return Errors::syntaxError;}
				theColName = command->current().data;

				if (!command->next()) {return Errors::syntaxError;}
				if (command->current().op != Operators::equal_op) return Errors::operatorExpected;
				if (!command->next()) {return Errors::syntaxError;} // Skip the =

				theData.ttype = command->current().type;
				theData.data = command->current().data;

				aSet.value().insert(std::pair<std::string, DataProvider>(theColName, theData));
				command->next();
			}
			return Errors::noError;
    });
		return *this;
	}

	// End the Builder 
	StatusResult PhraseParser::parse() {
		StatusResult theResult{Errors::noError};
		for (auto& phrase : phrases) {
			if (optionalMultipleFlag) {
				size_t thePos;
				StatusResult theOptionalResult;
				do {
					thePos = command->pos();
					theOptionalResult = phrase();
				} while (theOptionalResult);
				command->setPos(thePos);
				if (optionalErrorFlag && command->more()) return theOptionalResult; // Allows Select to return an error
				optionalMultipleFlag = false;
			} else {
				if (phrase.requiresToken()) {
					if (!command->more()) {
						return StatusResult{Errors::syntaxError};
					}
				}
				theResult = phrase();
				if (theResult == Errors::stopIfFlag) {
					theResult = Errors::noError;
					break;
				}
				if (!theResult) break;
			}
		}
		return theResult;
	}

  PhraseParser& PhraseParser::tableField(DataProvider& aDataProvider) {
    phrases.emplace_back([&aDataProvider, this]() {
      aDataProvider = parseTableField(); 
      command->next(); 
	    return Errors::noError;
    });
    return *this;
 }

  PhraseParser& PhraseParser::commaSeparatedDataProviders(std::vector<DataProvider> &output) {
		phrases.emplace_back([&output, this]() {
			output.push_back(parseTableField());
			command->next();
			while (command->more() && command->current().pu == Punctuations::comma_pu) {
				command->next();
				output.push_back(parseTableField());
				command->next();
			}
			return Errors::noError;
		});
		return *this;
 }

	DataProvider PhraseParser::parseTableField() {
		if ((command->pos() + 1 < command->size()) && command->peek().op == Operators::dot_op) {
			DataProvider theTemp{command->peek(2).data, TokenType::function, command->current().data};
			command->next(2);
			return theTemp;
		}
		else {
			return DataProvider{command->current().data, command->current().type};
		}
	}

	PhraseParser& PhraseParser::optionalPhraseMap(const PhraseMap& aPhraseMap, std::function<void(PhraseType)> aCallback) {
		phrases.emplace_back([aPhraseMap, aCallback, this]() {
			size_t thePos{command->pos()};
			PhraseType thePhraseType = matchPhrase(aPhraseMap);
			if (thePhraseType != PhraseType::unknown) {
				aCallback(thePhraseType);
				return Errors::noError;
			}
			command->setPos(thePos); // revert to the original position if the phrase type is unknown
			return Errors::noError;
    }, false);
		return *this;
	}

	PhraseType PhraseParser::matchPhrase(const PhraseMap& aPhraseMap) {
		std::vector<Token> theSubCommand;
		PhraseType thePhraseType{PhraseType::unknown};
		while (command->more()) {
			Token theToken = command->current();
			command->next();
			theSubCommand.push_back(theToken);
			thePhraseType = Phrasalizer{aPhraseMap}.getPhraseType(theSubCommand);
			if (thePhraseType != PhraseType::unknown) {
				break;
			}
		}
		return thePhraseType;
	}

} // namespace ECE141