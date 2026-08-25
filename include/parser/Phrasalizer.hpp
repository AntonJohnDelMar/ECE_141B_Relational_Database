#ifndef Phrasalizer_hpp
#define Phrasalizer_hpp

#include <iostream>
#include <variant>
#include "tokenizer/Tokenizer.hpp"
#include "misc/Errors.hpp"
#include "tokenizer/keywords.hpp"
#include "parser/Command.hpp"

namespace ECE141 {
	class AppController; // Forward declare

	enum class WildCard {wild_card};
	using VariantToken = std::variant<TokenType, Keywords, Operators, Punctuations, WildCard>;
	using Phrase = std::vector<VariantToken>;

	enum class PhraseType {
		unknown = 0, create_db, drop_db, show_db, use_db, dump_db, create_tb, drop_tb,
		describe_tb, show_tb, varchar_type, bool_type, timestamp_type, float_type,
		int_type, not_null_arg, default_arg, auto_increment_arg, primary_key_arg,
		end_var_type, error_identifier_tb, error_var_type, error_varname_type, 
		error_open_parentheses_tb, error_identifier, asc_clause, desc_clause,
		cross_join_type, left_join_type, right_join_type, full_join_type,
		inner_join_type
	};

	using PhraseMap = std::map<PhraseType, Phrase>;

	struct Phrasalizer {
		Phrasalizer(const PhraseMap& aPhraseMap) : phraseMap{aPhraseMap} {};
		bool matchPattern(Phrase aPhrase, Command aCommand) {
			if (aCommand.size() != aPhrase.size()) return false;
			for (int i = 0; i < aPhrase.size(); i++) {
				if (std::holds_alternative<WildCard>(aPhrase[i])) continue;
				if (aPhrase[i] != [&] {
					switch (aCommand[i].type) {
					case TokenType::keyword: return VariantToken{aCommand[i].keyword};
					case TokenType::punctuation: return VariantToken{aCommand[i].pu};
					case TokenType::operators: return VariantToken{aCommand[i].op};
					default: return VariantToken{aCommand[i].type};
					}}()) return false;
			}
			return true;
		}

		PhraseType getPhraseType(Command aCommand) {
			for (auto& [thePhraseType, thePhrase] : phraseMap) {
				if (matchPattern(thePhrase, aCommand)) return thePhraseType;
			}
			return PhraseType::unknown;
		}
	protected:
		const PhraseMap& phraseMap;
	};

}

#endif /* Phrasalier_hpp */