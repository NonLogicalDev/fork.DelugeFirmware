// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstring>

namespace deluge::fx_routing {
// Preset files written by this firmware contain only nested tags, attributes,
// whitespace, an optional XML declaration and comments. This bounded scanner
// checks tag names and closing delimiters before the permissive XML reader runs.
// It intentionally rejects XML text nodes and DTDs, neither of which a preset
// produced by this writer needs. No allocation or file access occurs here.
class PresetXmlEnvelope {
public:
	bool feed(const char* bytes, size_t size) {
		for (size_t i = 0; i < size && valid_; ++i) step(bytes[i]);
		return valid_;
	}
	bool complete() const { return valid_ && state_ == Text && rootSeen_ && rootClosed_ && depth_ == 0; }

private:
	enum State { Text, AfterLt, OpenName, InOpen, InQuote, SelfClose, CloseName, CloseSpace,
	             Processing, ProcessingQuestion, Bang, CommentStart, Comment, CommentDash, CommentEnd };
	static bool space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }
	static bool nameChar(char c) {
		return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')
		       || c == '_' || c == '-' || c == ':' || c == '.';
	}
	bool append(char c) {
		if (!nameChar(c) || nameLength_ + 1 >= sizeof(name_)) return false;
		name_[nameLength_++] = c; name_[nameLength_] = '\0'; return true;
	}
	void startName(char c, State next) { nameLength_ = 0; name_[0] = '\0'; valid_ = append(c); state_ = next; }
	void openName() {
		if (depth_ == kDepth || (!depth_ && (rootSeen_ || std::strcmp(name_, "fxRoutingPreset")))) { valid_ = false; return; }
		if (!depth_) rootSeen_ = true;
		std::strcpy(stack_[depth_++], name_);
	}
	void closeName() {
		if (!depth_ || std::strcmp(stack_[depth_ - 1], name_)) { valid_ = false; return; }
		if (!--depth_) rootClosed_ = true;
	}
	void step(char c) {
		switch (state_) {
		case Text:
			if (c == '<') state_ = AfterLt;
			else if (!space(c)) valid_ = false;
			break;
		case AfterLt:
			if (c == '?') { if (rootSeen_) valid_ = false; else state_ = Processing; }
			else if (c == '!') state_ = Bang;
			else if (c == '/') { nameLength_ = 0; name_[0] = '\0'; state_ = CloseName; }
			else startName(c, OpenName);
			break;
		case OpenName:
			if (space(c)) { openName(); state_ = InOpen; }
			else if (c == '>') { openName(); state_ = Text; }
			else if (c == '/') { openName(); state_ = SelfClose; }
			else valid_ = append(c);
			break;
		case InOpen:
			if (c == '"' || c == '\'') { quote_ = c; state_ = InQuote; }
			else if (c == '>') state_ = Text;
			else if (c == '/') state_ = SelfClose;
			else if (c == '<') valid_ = false;
			break;
		case InQuote:
			if (c == quote_) state_ = InOpen;
			else if (c == '<') valid_ = false;
			break;
		case SelfClose:
			if (c != '>' || !depth_) valid_ = false;
			else { if (!--depth_) rootClosed_ = true; state_ = Text; }
			break;
		case CloseName:
			if (c == '>') { if (!nameLength_) valid_ = false; else closeName(); state_ = Text; }
			else if (space(c)) { if (!nameLength_) valid_ = false; else state_ = CloseSpace; }
			else valid_ = append(c);
			break;
		case CloseSpace:
			if (c == '>') { closeName(); state_ = Text; }
			else if (!space(c)) valid_ = false;
			break;
		case Processing: if (c == '?') state_ = ProcessingQuestion; break;
		case ProcessingQuestion: state_ = c == '>' ? Text : c == '?' ? ProcessingQuestion : Processing; break;
		case Bang: state_ = c == '-' ? CommentStart : Text; if (c != '-') valid_ = false; break;
		case CommentStart: state_ = c == '-' ? Comment : Text; if (c != '-') valid_ = false; break;
		case Comment: if (c == '-') state_ = CommentDash; break;
		case CommentDash: state_ = c == '-' ? CommentEnd : Comment; break;
		case CommentEnd: state_ = c == '>' ? Text : c == '-' ? CommentEnd : Comment; break;
		}
	}
	static constexpr size_t kDepth = 8;
	State state_{Text};
	char name_[32]{};
	char stack_[kDepth][32]{};
	size_t nameLength_{}, depth_{};
	char quote_{};
	bool valid_{true}, rootSeen_{}, rootClosed_{};
};
} // namespace deluge::fx_routing
