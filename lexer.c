#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h> //#notice

#include "lexer.h"
#include "utils.h"

#define MAX_STRING_LEN 4096

Token *tokens;	// single linked list of tokens
Token *lastTk;		// the last token in list

int line=1;		// the current line in the input file

const char* tokenCodeStr[] = {
	"ID",
	"TYPE_CHAR","TYPE_DOUBLE","ELSE","IF","TYPE_INT","RETURN","STRUCT","VOID","WHILE",
	"COMMA","SEMICOLON","LPAR","RPAR","LBRACKET","RBRACKET","LACC","RACC","END",
	"ASSIGN","EQUAL","ADD","SUB","MUL","DIV","DOT","AND","OR","NOT","NOTEQ","LESS","LESSEQ","GREATER","GREATEREQ",
	"INT","DOUBLE","CHAR","STRING",
	"SPACE","LINECOMMENT"
};

// adds a token to the end of the tokens list and returns it
// sets its code and line
Token *addTk(int code){
	Token *tk=safeAlloc(sizeof(Token));
	tk->code=code;
	tk->line=line;
	tk->next=NULL;
	if(lastTk){
		lastTk->next=tk;
		}else{
		tokens=tk;
		}
	lastTk=tk;
	return tk;
	}

char *extract(const char *begin,const char *end){
    int len = (int)(end - begin);
    char *text = safeAlloc(len + 1);
    memcpy(text, begin, len);
    text[len] = '\0';
    return text;
}

static int getKeywordCode(const char* text) {
	if (strcmp(text, "char") == 0) return TYPE_CHAR;
	if (strcmp(text, "double") == 0) return TYPE_DOUBLE;
	if (strcmp(text, "else") == 0) return ELSE;
	if (strcmp(text, "if") == 0) return IF;
	if (strcmp(text, "int") == 0) return TYPE_INT;
	if (strcmp(text, "return") == 0) return RETURN;
	if (strcmp(text, "struct") == 0) return STRUCT;
	if (strcmp(text, "void") == 0) return VOID;
	if (strcmp(text, "while") == 0) return WHILE;
	return ID;
}

static char getEscapedChar(char c) {
	switch (c) {
	case 'a': return '\a';
	case 'b': return '\b';
	case 'f': return '\f';
	case 'n': return '\n';
	case 'r': return '\r';
	case 't': return '\t';
	case 'v': return '\v';
	case '\\': return '\\';
	case '\'': return '\'';
	case '"': return '"';		//#notice ('"' not '/"')
	case '0': return '\0';
	default: err("secventa escape invalida: \\%c", c);
	}
	return '\0';
}

Token* tokenize(const char* pch) {
	enum {
		S_START,
		S_SPACE,
		S_ID,
		S_ID_FINAL,
		S_INT,
		S_REAL_FRAC,
		S_EXP_START,
		S_EXP_SIGN,
		S_EXP_DIGITS,
		S_NUMBER_FINAL,
		S_SLASH,
		S_LINE_COMMENT,
		S_LINE_COMMENT_FINAL,
		S_ASSIGN,
		S_NOT,
		S_LESS,
		S_GREATER,
		S_AND,
		S_OR,
		S_CHAR_START,
		S_CHAR_ESCAPE,
		S_CHAR_END,
		S_STRING,
		S_STRING_ESCAPE
	} state = S_START;

	const char* start = NULL;
	Token* tk = NULL;
	char chValue = '\0';
	char buffer[MAX_STRING_LEN];
	int n = 0;
	int isDouble = 0;

	tokens = NULL;
	lastTk = NULL;
	line = 1;

	for (;;) {
		char ch = *pch;

		switch (state) {
		case S_START:
			if (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r') {
				state = S_SPACE;
			}
			else if (isalpha((unsigned char)ch) || ch == '_') {
				start = pch;
				pch++;
				state = S_ID;
			}
			else if (isdigit((unsigned char)ch)) {
				start = pch;
				isDouble = 0;
				pch++;
				state = S_INT;
			}
			else if (ch == '\0') {
				addTk(END);
				return tokens;
			}
			else if (ch == ',') {
				addTk(COMMA);
				pch++;
			}
			else if (ch == ';') {
				addTk(SEMICOLON);
				pch++;
			}
			else if (ch == '(') {
				addTk(LPAR);
				pch++;
			}
			else if (ch == ')') {
				addTk(RPAR);
				pch++;
			}
			else if (ch == '[') {
				addTk(LBRACKET);
				pch++;
			}
			else if (ch == ']') {
				addTk(RBRACKET);
				pch++;
			}
			else if (ch == '{') {
				addTk(LACC);
				pch++;
			}
			else if (ch == '}') {
				addTk(RACC);
				pch++;
			}
			else if (ch == '+') {
				addTk(ADD);
				pch++;
			}
			else if (ch == '-') {
				addTk(SUB);
				pch++;
			}
			else if (ch == '*') {
				addTk(MUL);
				pch++;
			}
			else if (ch == '.') {
				addTk(DOT);
				pch++;
			}
			else if (ch == '/') {
				pch++;
				state = S_SLASH;
			}
			else if (ch == '=') {
				pch++;
				state = S_ASSIGN;
			}
			else if (ch == '!') {
				pch++;
				state = S_NOT;
			}
			else if (ch == '<') {
				pch++;
				state = S_LESS;
			}
			else if (ch == '>') {
				pch++;
				state = S_GREATER;
			}
			else if (ch == '&') {
				pch++;
				state = S_AND;
			}
			else if (ch == '|') {
				pch++;
				state = S_OR;
			}
			else if (ch == '\'') {
				pch++;
				state = S_CHAR_START;
			}
			else if (ch == '"') {
				pch++;
				n = 0;
				state = S_STRING;
			}
			else {
				err("invalid char: %c (%d)", ch, ch);
			}
			break;

		case S_SPACE:
			if (ch == ' ' || ch == '\t') {
				pch++;
			}
			else if (ch == '\r') {
				if (pch[1] == '\n') {
					pch += 2;
				}
				else {
					pch++;
				}
				line++;
			}
			else if (ch == '\n') {
				line++;
				pch++;
			}
			else {
				addTk(SPACE);
				state = S_START;
			}
			break;

		case S_ID:
			if (isalnum((unsigned char)ch) || ch == '_') {
				pch++;
			}
			else {
				state = S_ID_FINAL;
			}
			break;

		case S_ID_FINAL:
		{
			char* text = extract(start, pch);
			int code = getKeywordCode(text);
			if (code == ID) {
				tk = addTk(ID);
				tk->text = text;
			}
			else {
				addTk(code);
				free(text);
			}
			state = S_START;
			break;
		}

		case S_INT:
			if (isdigit((unsigned char)ch)) {
				pch++;
			}
			else if (ch == '.') {
				isDouble = 1;
				pch++;
				if (!isdigit((unsigned char)*pch)) {
					err("dupa punct este nevoie de o cifra");
				}
				state = S_REAL_FRAC;
			}
			else if (ch == 'e' || ch == 'E') {
				isDouble = 1;
				pch++;
				state = S_EXP_START;
			}
			else {
				state = S_NUMBER_FINAL;
			}
			break;

		case S_REAL_FRAC:
			if (isdigit((unsigned char)ch)) {
				pch++;
			}
			else if (ch == 'e' || ch == 'E') {
				pch++;
				state = S_EXP_START;
			}
			else {
				state = S_NUMBER_FINAL;
			}
			break;

		case S_EXP_START:
			if (ch == '+' || ch == '-') {
				pch++;
				state = S_EXP_SIGN;
			}
			else if (isdigit((unsigned char)ch)) {
				pch++;
				state = S_EXP_DIGITS;
			}
			else {
				err("dupa e/E este nevoie de o cifra");
			}
			break;

		case S_EXP_SIGN:
			if (!isdigit((unsigned char)ch)) {
				err("dupa e/E este nevoie de o cifra");
			}
			pch++;
			state = S_EXP_DIGITS;
			break;

		case S_EXP_DIGITS:
			if (isdigit((unsigned char)ch)) {
				pch++;
			}
			else {
				state = S_NUMBER_FINAL;
			}
			break;

		case S_NUMBER_FINAL:
		{
			char* text = extract(start, pch);
			if (isDouble) {
				tk = addTk(DOUBLE);
				tk->d = strtod(text, NULL);
			}
			else {
				tk = addTk(INT);
				tk->i = (int)strtol(text, NULL, 10);
			}
			free(text);
			state = S_START;
			break;
		}

		case S_SLASH:
			if (ch == '/') {
				pch++;
				state = S_LINE_COMMENT;
			}
			else {
				addTk(DIV);
				state = S_START;
			}
			break;

		case S_LINE_COMMENT:
			if (ch != '\0' && ch != '\n' && ch != '\r') {
				pch++;
			}
			else {
				state = S_LINE_COMMENT_FINAL;
			}
			break;

		case S_LINE_COMMENT_FINAL:
			addTk(LINECOMMENT);
			state = S_START;
			break;

		case S_ASSIGN:
			if (ch == '=') {
				pch++;
				addTk(EQUAL);
			}
			else {
				addTk(ASSIGN);
			}
			state = S_START;
			break;

		case S_NOT:
			if (ch == '=') {
				pch++;
				addTk(NOTEQ);
			}
			else {
				addTk(NOT);
			}
			state = S_START;
			break;

		case S_LESS:
			if (ch == '=') {
				pch++;
				addTk(LESSEQ);
			}
			else {
				addTk(LESS);
			}
			state = S_START;
			break;

		case S_GREATER:
			if (ch == '=') {
				pch++;
				addTk(GREATEREQ);
			}
			else {
				addTk(GREATER);
			}
			state = S_START;
			break;

		case S_AND:
			if (ch == '&') {
				pch++;
				addTk(AND);
				state = S_START;
			}
			else {
				err("invalid char: %c (%d)", ch, ch);
			}
			break;

		case S_OR:
			if (ch == '|') {
				pch++;
				addTk(OR);
				state = S_START;
			}
			else {
				err("invalid char: %c (%d)", ch, ch);
			}
			break;

		case S_CHAR_START:
			if (ch == '\0' || ch == '\n' || ch == '\r') {
				err("constanta caracter neincheiata");
			}
			if (ch == '\\') {
				pch++;
				state = S_CHAR_ESCAPE;
			}
			else if (ch == '\'') {
				err("constanta caracter vida");
			}
			else {
				chValue = ch;
				pch++;
				state = S_CHAR_END;
			}
			break;

		case S_CHAR_ESCAPE:
			if (ch == '\0') {
				err("constanta caracter neincheiata");
			}
			chValue = getEscapedChar(ch);
			pch++;
			state = S_CHAR_END;
			break;

		case S_CHAR_END:
			if (ch != '\'') {
				err("lipseste apostroful de inchidere la constanta caracter");
			}
			pch++;
			tk = addTk(CHAR);
			tk->c = chValue;
			state = S_START;
			break;

		case S_STRING:
			if (ch == '"') {
				pch++;
				buffer[n] = '\0';
				tk = addTk(STRING);
				tk->text = extract(buffer, buffer + n);
				state = S_START;
			}
			else if (ch == '\0' || ch == '\n' || ch == '\r') {
				err("string neinchis");
			}
			else if (ch == '\\') {
				pch++;
				state = S_STRING_ESCAPE;
			}
			else {
				if (n >= MAX_STRING_LEN - 1) {
					err("string prea lung");
				}
				buffer[n++] = ch;
				pch++;
			}
			break;

		case S_STRING_ESCAPE:
			if (ch == '\0') {
				err("string neinchis");
			}
			if (n >= MAX_STRING_LEN - 1) {
				err("string prea lung");
			}
			buffer[n++] = getEscapedChar(ch);
			pch++;
			state = S_STRING;
			break;
		}
	}
}

void showTokens(const Token* tokens, FILE* out) {		//#notice
	for (const Token* tk = tokens;tk;tk = tk->next) {
		fprintf(out, "%d\t%s", tk->line, tokenCodeStr[tk->code]);

		if (tk->code == ID || tk->code == STRING) {
			fprintf(out, ":%s", tk->text);
		}
		else if (tk->code == INT) {
			fprintf(out, ":%d", tk->i);
		}
		else if (tk->code == DOUBLE) {
			fprintf(out, ":%.2f", tk->d);
		}
		else if (tk->code == CHAR) {
			if (tk->c == '\n') fprintf(out, ":'\\n'");
			else if (tk->c == '\t') fprintf(out, ":'\\t'");
			else if (tk->c == '\r') fprintf(out, ":'\\r'");
			else if (tk->c == '\0') fprintf(out, ":'\\0'");
			else fprintf(out, ":'%c'", tk->c);
		}

		fprintf(out, "\n");
	}
}