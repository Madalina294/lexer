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
		ST_0 = 0,   // initial state
		ST_2 = 2,   // [0-9]* (integer body)
		ST_3 = 3,   // INT final
		ST_7 = 7,   // after dot in numeric literal
		ST_8 = 8,   // first digit after dot (REAL path)
		ST_9 = 9,   // [0-9]* fractional digits
		ST_10 = 10, // REAL final
		ST_11 = 11, // after e/E
		ST_12 = 12, // after exponent sign
		ST_13 = 13, // [0-9]* exponent digits
		ST_14 = 14, // COMMA final
		ST_15 = 15, // SEMICOLON final
		ST_16 = 16, // LPAR final
		ST_17 = 17, // RPAR final
		ST_18 = 18, // LBRACKET final
		ST_19 = 19, // RBRACKET final
		ST_20 = 20, // LACC final
		ST_21 = 21, // RACC final
		ST_22 = 22, // END final
		ST_23 = 23, // ADD final
		ST_24 = 24, // SUB final
		ST_25 = 25, // MUL final
		ST_26 = 26, // DIV final
		ST_27 = 27, // DOT final
		ST_28 = 28, // after '='
		ST_29 = 29, // EQUAL final
		ST_30 = 30, // ASSIGN final
		ST_31 = 31, // after '!'
		ST_32 = 32, // NOTEQ final
		ST_33 = 33, // NOT final
		ST_34 = 34, // inside string
		ST_35 = 35, // STRING final
		ST_36 = 36, // ID body
		ST_37 = 37, // ID/keyword final
		ST_38 = 38, // after opening apostrophe
		ST_39 = 39, // char value consumed
		ST_40 = 40, // CHAR final
		ST_41 = 41, // after '<'
		ST_42 = 42, // LESSEQ final
		ST_43 = 43, // LESS final
		ST_45 = 45, // after '>'
		ST_46 = 46, // GREATEREQ final
		ST_47 = 47, // GREATER final
		ST_48 = 48, // after '/' (div or line comment)
		ST_49 = 49, // inside line comment
		ST_50 = 50, // LINECOMMENT final
		ST_51 = 51, // after '&'
		ST_52 = 52, // after '|'
		ST_53 = 53, // SPACE sequence
		ST_54 = 54  // after backslash in string
	} state = ST_0;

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
		case ST_0:
			if (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r') {
				state = ST_53;
			}
			else if (isalpha((unsigned char)ch) || ch == '_') {
				start = pch;
				pch++;
				state = ST_36;
			}
			else if (isdigit((unsigned char)ch)) {
				start = pch;
				isDouble = 0;
				pch++;
				state = ST_2;
			}
			else if (ch == '\0') {
				state = ST_22;
			}
			else if (ch == ',') {
				pch++;
				state = ST_14;
			}
			else if (ch == ';') {
				pch++;
				state = ST_15;
			}
			else if (ch == '(') {
				pch++;
				state = ST_16;
			}
			else if (ch == ')') {
				pch++;
				state = ST_17;
			}
			else if (ch == '[') {
				pch++;
				state = ST_18;
			}
			else if (ch == ']') {
				pch++;
				state = ST_19;
			}
			else if (ch == '{') {
				pch++;
				state = ST_20;
			}
			else if (ch == '}') {
				pch++;
				state = ST_21;
			}
			else if (ch == '+') {
				pch++;
				state = ST_23;
			}
			else if (ch == '-') {
				pch++;
				state = ST_24;
			}
			else if (ch == '*') {
				pch++;
				state = ST_25;
			}
			else if (ch == '.') {
				pch++;
				state = ST_27;
			}
			else if (ch == '/') {
				pch++;
				state = ST_48;
			}
			else if (ch == '=') {
				pch++;
				state = ST_28;
			}
			else if (ch == '!') {
				pch++;
				state = ST_31;
			}
			else if (ch == '<') {
				pch++;
				state = ST_41;
			}
			else if (ch == '>') {
				pch++;
				state = ST_45;
			}
			else if (ch == '&') {
				pch++;
				state = ST_51;
			}
			else if (ch == '|') {
				pch++;
				state = ST_52;
			}
			else if (ch == '\'') {
				pch++;
				state = ST_38;
			}
			else if (ch == '"') {
				pch++;
				n = 0;
				state = ST_34;
			}
			else {
				err("invalid char: %c (%d)", ch, ch);
			}
			break;

		case ST_53:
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
				state = ST_0;
			}
			break;

		case ST_36:
			if (isalnum((unsigned char)ch) || ch == '_') {
				pch++;
			}
			else {
				state = ST_37;
			}
			break;

		case ST_37:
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
			state = ST_0;
			break;
		}

		case ST_2:
			if (isdigit((unsigned char)ch)) {
				pch++;
			}
			else if (ch == '.') {
				isDouble = 1;
				pch++;
				if (!isdigit((unsigned char)*pch)) {
					err("dupa punct este nevoie de o cifra");
				}
				state = ST_8;
			}
			else if (ch == 'e' || ch == 'E') {
				isDouble = 1;
				pch++;
				state = ST_11;
			}
			else {
				state = ST_3;
			}
			break;

		case ST_8:
			pch++;
			state = ST_9;
			break;

		case ST_9:
			if (isdigit((unsigned char)ch)) {
				pch++;
			}
			else if (ch == 'e' || ch == 'E') {
				pch++;
				state = ST_11;
			}
			else {
				state = ST_10;
			}
			break;

		case ST_11:
			if (ch == '+' || ch == '-') {
				pch++;
				state = ST_12;
			}
			else if (isdigit((unsigned char)ch)) {
				pch++;
				state = ST_13;
			}
			else {
				err("dupa e/E este nevoie de o cifra");
			}
			break;

		case ST_12:
			if (!isdigit((unsigned char)ch)) {
				err("dupa e/E este nevoie de o cifra");
			}
			pch++;
			state = ST_13;
			break;

		case ST_13:
			if (isdigit((unsigned char)ch)) {
				pch++;
			}
			else {
				state = ST_10;
			}
			break;

		case ST_3:
		{
			char* text = extract(start, pch);
			tk = addTk(INT);
			tk->i = (int)strtol(text, NULL, 10);
			free(text);
			state = ST_0;
			break;
		}

		case ST_10:
		{
			char* text = extract(start, pch);
			tk = addTk(DOUBLE);
			tk->d = strtod(text, NULL);
			free(text);
			state = ST_0;
			break;
		}

		case ST_14: addTk(COMMA); state = ST_0; break;
		case ST_15: addTk(SEMICOLON); state = ST_0; break;
		case ST_16: addTk(LPAR); state = ST_0; break;
		case ST_17: addTk(RPAR); state = ST_0; break;
		case ST_18: addTk(LBRACKET); state = ST_0; break;
		case ST_19: addTk(RBRACKET); state = ST_0; break;
		case ST_20: addTk(LACC); state = ST_0; break;
		case ST_21: addTk(RACC); state = ST_0; break;
		case ST_22: addTk(END); return tokens;
		case ST_23: addTk(ADD); state = ST_0; break;
		case ST_24: addTk(SUB); state = ST_0; break;
		case ST_25: addTk(MUL); state = ST_0; break;
		case ST_26: addTk(DIV); state = ST_0; break;
		case ST_27: addTk(DOT); state = ST_0; break;

		case ST_48:
			if (ch == '/') {
				pch++;
				state = ST_49;
			}
			else {
				state = ST_26;
			}
			break;

		case ST_49:
			if (ch != '\0' && ch != '\n' && ch != '\r') {
				pch++;
			}
			else {
				state = ST_50;
			}
			break;

		case ST_50:
			addTk(LINECOMMENT);
			state = ST_0;
			break;

		case ST_28:
			if (ch == '=') {
				pch++;
				state = ST_29;
			}
			else {
				state = ST_30;
			}
			break;

		case ST_29: addTk(EQUAL); state = ST_0; break;
		case ST_30: addTk(ASSIGN); state = ST_0; break;

		case ST_31:
			if (ch == '=') {
				pch++;
				state = ST_32;
			}
			else {
				state = ST_33;
			}
			break;

		case ST_32: addTk(NOTEQ); state = ST_0; break;
		case ST_33: addTk(NOT); state = ST_0; break;

		case ST_41:
			if (ch == '=') {
				pch++;
				state = ST_42;
			}
			else {
				state = ST_43;
			}
			break;

		case ST_42: addTk(LESSEQ); state = ST_0; break;
		case ST_43: addTk(LESS); state = ST_0; break;

		case ST_45:
			if (ch == '=') {
				pch++;
				state = ST_46;
			}
			else {
				state = ST_47;
			}
			break;

		case ST_46: addTk(GREATEREQ); state = ST_0; break;
		case ST_47: addTk(GREATER); state = ST_0; break;

		case ST_51:
			if (ch == '&') {
				pch++;
				addTk(AND);
				state = ST_0;
			}
			else {
				err("invalid char: %c (%d)", ch, ch);
			}
			break;

		case ST_52:
			if (ch == '|') {
				pch++;
				addTk(OR);
				state = ST_0;
			}
			else {
				err("invalid char: %c (%d)", ch, ch);
			}
			break;

		case ST_38:
			if (ch == '\0' || ch == '\n' || ch == '\r') {
				err("constanta caracter neincheiata");
			}
			if (ch == '\\') {
				pch++;
				if (*pch == '\0') {
					err("constanta caracter neincheiata");
				}
				chValue = getEscapedChar(*pch);
				pch++;
				state = ST_39;
			}
			else if (ch == '\'') {
				err("constanta caracter vida");
			}
			else {
				chValue = ch;
				pch++;
				state = ST_39;
			}
			break;

		case ST_39:
			if (ch != '\'') {
				err("lipseste apostroful de inchidere la constanta caracter");
			}
			pch++;
			state = ST_40;
			break;

		case ST_40:
			tk = addTk(CHAR);
			tk->c = chValue;
			state = ST_0;
			break;

		case ST_34:
			if (ch == '"') {
				pch++;
				state = ST_35;
			}
			else if (ch == '\0' || ch == '\n' || ch == '\r') {
				err("string neinchis");
			}
			else if (ch == '\\') {
				pch++;
				state = ST_54;
			}
			else {
				if (n >= MAX_STRING_LEN - 1) {
					err("string prea lung");
				}
				buffer[n++] = ch;
				pch++;
			}
			break;

		case ST_54:
			if (ch == '\0') {
				err("string neinchis");
			}
			if (n >= MAX_STRING_LEN - 1) {
				err("string prea lung");
			}
			buffer[n++] = getEscapedChar(ch);
			pch++;
			state = ST_34;
			break;

		case ST_35:
			buffer[n] = '\0';
			tk = addTk(STRING);
			tk->text = extract(buffer, buffer + n);
			state = ST_0;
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