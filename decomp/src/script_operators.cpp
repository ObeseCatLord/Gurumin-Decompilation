// The script expression evaluator's operator step.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "listbank.h"
#include "char_hikari.h"
#include "script_library_builtin.h"

// Operator codes: the first operator character plus the second (or 0) times 0x100, as ApplyOperator reads them.
#define OP_PREFIX 't'
#define OP_MODULO '%'
#define OP_MULTIPLY '*'
#define OP_ADD '+'
#define OP_SUBTRACT '-'
#define OP_DIVIDE '/'
#define OP_LESS '<'
#define OP_GREATER '>'
#define OP_EQUALS_SIGN 0x3d00
#define OP_LESS_EQUAL (OP_LESS | OP_EQUALS_SIGN)
#define OP_GREATER_EQUAL (OP_GREATER | OP_EQUALS_SIGN)
#define OP_EQUAL ('=' | OP_EQUALS_SIGN)
#define OP_NOT_EQUAL ('!' | OP_EQUALS_SIGN)
#define OP_MODULO_ASSIGN (OP_MODULO | OP_EQUALS_SIGN)
#define OP_MULTIPLY_ASSIGN (OP_MULTIPLY | OP_EQUALS_SIGN)
#define OP_ADD_ASSIGN (OP_ADD | OP_EQUALS_SIGN)
#define OP_SUBTRACT_ASSIGN (OP_SUBTRACT | OP_EQUALS_SIGN)
#define OP_DIVIDE_ASSIGN (OP_DIVIDE | OP_EQUALS_SIGN)
#define OP_AND ('&' | '&' << 8)
#define OP_OR ('|' | '|' << 8)
// Unary operators are tagged with OP_PREFIX: "t!" not, "t+" increment, "t-" decrement, "tp" plus, "tm" minus.
#define OP_NOT (OP_PREFIX | '!' << 8)
#define OP_INCREMENT (OP_PREFIX | '+' << 8)
#define OP_DECREMENT (OP_PREFIX | '-' << 8)
#define OP_PLUS (OP_PREFIX | 'p' << 8)
#define OP_MINUS (OP_PREFIX | 'm' << 8)

// The operands of the current nesting level.
#define LEFT operands[depth * LISTBANK_OPERANDS_PER_LEVEL]
#define RIGHT operands[depth * LISTBANK_OPERANDS_PER_LEVEL + 1]

// 0x10004b10 (ListBank::ApplyOperator). Applies the operator `op` (two characters, see the OP_ codes; "t" first
// = unary) to the operands at the current nesting level: slot 0 on the left, slot 1 on the right. The operands are
// first brought to one type: that of the left operand if it is a float or text, else a float when the right one
// is, else int (a unary operator uses the left operand's type). A text operand turned into a number reads as
// atol/atof; a number turned into text becomes its decimal text. The result goes to *result with its type in
// resultType: comparisons give 0 or 1 in the operands' type, `+` joins two texts (dropping the closing quote of
// the left one and the opening quote of the right one), and an operator that is not defined for text gives empty
// text. Returns 0.
int ListBank::ApplyOperator(const char *op)
{
    char type = SCRIPT_TYPE_INT;
    int count;
    if (op[0] == OP_PREFIX)
    {
        if (operandTypes[depth * LISTBANK_OPERANDS_PER_LEVEL] == SCRIPT_TYPE_FLOAT)
            type = operandTypes[depth * LISTBANK_OPERANDS_PER_LEVEL];
        else if (operandTypes[depth * LISTBANK_OPERANDS_PER_LEVEL] == SCRIPT_TYPE_TEXT)
            type = operandTypes[depth * LISTBANK_OPERANDS_PER_LEVEL];
        else if (operandTypes[depth * LISTBANK_OPERANDS_PER_LEVEL] == SCRIPT_TYPE_INT)
            type = SCRIPT_TYPE_INT;
        count = 1;
    }
    else
    {
        if (operandTypes[depth * LISTBANK_OPERANDS_PER_LEVEL] == SCRIPT_TYPE_FLOAT)
            type = operandTypes[depth * LISTBANK_OPERANDS_PER_LEVEL];
        else if (operandTypes[depth * LISTBANK_OPERANDS_PER_LEVEL] == SCRIPT_TYPE_TEXT)
            type = operandTypes[depth * LISTBANK_OPERANDS_PER_LEVEL];
        else if (operandTypes[depth * LISTBANK_OPERANDS_PER_LEVEL] == SCRIPT_TYPE_INT && operandTypes[depth * LISTBANK_OPERANDS_PER_LEVEL + 1] == SCRIPT_TYPE_FLOAT)
            type = SCRIPT_TYPE_FLOAT;
        else if (operandTypes[depth * LISTBANK_OPERANDS_PER_LEVEL] == SCRIPT_TYPE_INT && operandTypes[depth * LISTBANK_OPERANDS_PER_LEVEL + 1] == SCRIPT_TYPE_INT)
            type = SCRIPT_TYPE_INT;
        else if (operandTypes[depth * LISTBANK_OPERANDS_PER_LEVEL] == SCRIPT_TYPE_INT && operandTypes[depth * LISTBANK_OPERANDS_PER_LEVEL + 1] == SCRIPT_TYPE_TEXT)
            type = SCRIPT_TYPE_INT;
        count = 2;
    }
    for (int slot = 0; slot < count; slot++)
    {
        char slotType = operandTypes[depth * LISTBANK_OPERANDS_PER_LEVEL + slot];
        if (type != slotType)
        {
            if (type == SCRIPT_TYPE_INT)
            {
                if (slotType == SCRIPT_TYPE_FLOAT)
                    operands[depth * LISTBANK_OPERANDS_PER_LEVEL + slot].i() = (int)operands[depth * LISTBANK_OPERANDS_PER_LEVEL + slot].f();
                else if (slotType == SCRIPT_TYPE_TEXT)
                {
                    long number = atol(operands[depth * LISTBANK_OPERANDS_PER_LEVEL + slot].text + 1);
                    operands[depth * LISTBANK_OPERANDS_PER_LEVEL + slot].i() = number;
                }
            }
            else if (type == SCRIPT_TYPE_FLOAT)
            {
                if (slotType == SCRIPT_TYPE_INT)
                    operands[depth * LISTBANK_OPERANDS_PER_LEVEL + slot].f() = (float)operands[depth * LISTBANK_OPERANDS_PER_LEVEL + slot].i();
                else if (slotType == SCRIPT_TYPE_TEXT)
                {
                    float number = (float)atof(operands[depth * LISTBANK_OPERANDS_PER_LEVEL + slot].text + 1);
                    operands[depth * LISTBANK_OPERANDS_PER_LEVEL + slot].f() = number;
                }
            }
            else if (type == SCRIPT_TYPE_TEXT)
            {
                if (slotType == SCRIPT_TYPE_INT)
                    sprintf(operands[depth * LISTBANK_OPERANDS_PER_LEVEL + slot].text, "%d", operands[depth * LISTBANK_OPERANDS_PER_LEVEL + slot].i());
                else if (slotType == SCRIPT_TYPE_FLOAT)
                    sprintf(operands[depth * LISTBANK_OPERANDS_PER_LEVEL + slot].text, "%f", operands[depth * LISTBANK_OPERANDS_PER_LEVEL + slot].f());
            }
        }
    }
    switch (op[1] * 0x100 + op[0])
    {
    case OP_ADD:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = RIGHT.i() + LEFT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = RIGHT.f() + LEFT.f();
            return 0;
        }
        if (type == SCRIPT_TYPE_TEXT)
        {
            LEFT.text[strlen(LEFT.text) - 1] = 0;
            strcat(LEFT.text, RIGHT.text + 1);
            self->resultType = SCRIPT_TYPE_TEXT;
            strcpy((char *)self->result, LEFT.text);
            return 0;
        }
        break;
    case OP_SUBTRACT:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = LEFT.i() - RIGHT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = LEFT.f() - RIGHT.f();
            return 0;
        }
        break;
    case OP_MULTIPLY:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = RIGHT.i() * LEFT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = RIGHT.f() * LEFT.f();
            return 0;
        }
        break;
    case OP_DIVIDE:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = LEFT.i() / RIGHT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = LEFT.f() / RIGHT.f();
            return 0;
        }
        break;
    case OP_MODULO:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = LEFT.i() % RIGHT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = (float)((int)LEFT.f() % (int)RIGHT.f());
            return 0;
        }
        break;
    case OP_LESS:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = LEFT.i() < RIGHT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = (float)(int)(LEFT.f() < RIGHT.f());
            return 0;
        }
        break;
    case OP_NOT:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = LEFT.i() == 0;
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = (float)(int)(LEFT.f() == 0.0f);
            return 0;
        }
        break;
    case OP_GREATER:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = LEFT.i() > RIGHT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = (float)(int)(LEFT.f() > RIGHT.f());
            return 0;
        }
        break;
    case OP_AND:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = (LEFT.i() != 0 && RIGHT.i() != 0) ? 1 : 0;
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = (float)((LEFT.f() != 0.0f && RIGHT.f() != 0.0f) ? 1 : 0);
            return 0;
        }
        break;
    case OP_DECREMENT:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = LEFT.i() - 1;
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = LEFT.f() - 1.0f;
            return 0;
        }
        break;
    case OP_INCREMENT:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = LEFT.i() + 1;
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = LEFT.f() + 1.0f;
            return 0;
        }
        break;
    case OP_NOT_EQUAL:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = LEFT.i() != RIGHT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = (float)(int)(LEFT.f() != RIGHT.f());
            return 0;
        }
        break;
    case OP_ADD_ASSIGN:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = RIGHT.i() + LEFT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = RIGHT.f() + LEFT.f();
            return 0;
        }
        if (type == SCRIPT_TYPE_TEXT)
        {
            LEFT.text[strlen(LEFT.text) - 1] = 0;
            strcat(LEFT.text, RIGHT.text + 1);
            self->resultType = SCRIPT_TYPE_TEXT;
            strcpy((char *)self->result, LEFT.text);
            return 0;
        }
        break;
    case OP_SUBTRACT_ASSIGN:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = LEFT.i() - RIGHT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = LEFT.f() - RIGHT.f();
            return 0;
        }
        break;
    case OP_MULTIPLY_ASSIGN:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = RIGHT.i() * LEFT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = RIGHT.f() * LEFT.f();
            return 0;
        }
        break;
    case OP_DIVIDE_ASSIGN:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = LEFT.i() / RIGHT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = LEFT.f() / RIGHT.f();
            return 0;
        }
        break;
    case OP_MODULO_ASSIGN:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = LEFT.i() % RIGHT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = (float)((int)LEFT.f() % (int)RIGHT.f());
            return 0;
        }
        break;
    case OP_LESS_EQUAL:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = LEFT.i() <= RIGHT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = (float)(int)(LEFT.f() <= RIGHT.f());
            return 0;
        }
        break;
    case OP_GREATER_EQUAL:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = LEFT.i() >= RIGHT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = (float)(int)(LEFT.f() >= RIGHT.f());
            return 0;
        }
        break;
    case OP_EQUAL:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = LEFT.i() == RIGHT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = (float)(int)(LEFT.f() == RIGHT.f());
            return 0;
        }
        break;
    case OP_MINUS:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = -LEFT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = -LEFT.f();
            return 0;
        }
        break;
    case OP_OR:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = (LEFT.i() != 0 || RIGHT.i() != 0) ? 1 : 0;
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = (float)((LEFT.f() != 0.0f || RIGHT.f() != 0.0f) ? 1 : 0);
            return 0;
        }
        break;
    case OP_PLUS:
        if (type == SCRIPT_TYPE_INT)
        {
            self->resultType = SCRIPT_TYPE_INT;
            *self->result = LEFT.i();
            return 0;
        }
        if (type == SCRIPT_TYPE_FLOAT)
        {
            self->resultType = SCRIPT_TYPE_FLOAT;
            *(float *)self->result = LEFT.i();
            return 0;
        }
        break;
    }
    if (type == SCRIPT_TYPE_TEXT)
    {
        self->resultType = SCRIPT_TYPE_TEXT;
        *(char *)self->result = 0;
    }
    return 0;
}

// Characters of the text copies the string comparison folds (the arguments are copied so they stay as written).
#define LIBRARY_TEXT_SIZE 0x200
// The kana fold tables: one two-character cp932 string per kana. The compare table has 0x60 entries; the table of
// replacements is written with 0x70 entries (the last 16 are fillers) and has room for 0xa0.
#define LIBRARY_KANA_COUNT 0x60
#define LIBRARY_FOLD_TABLE_SIZE 0xa0
// cp932 characters are two bytes: the fold works on pairs of bytes.
#define LIBRARY_CHARACTER_BYTES 2
// A filler entry of the fold tables (a character that never occurs in the scripts: the hole of a gojuon row).
#define KANA_FILLER "\x87\x8a"


// Turns every katakana pair of the cp932 text `text` into the hiragana pair at the same index of `hiragana`
// (`katakana` lists the pairs to look for); other characters stay. Used by strcmp below.
static __forceinline void FoldKatakana(char *text, char (*katakana)[4], char (*hiragana)[4])
{
    int length = strlen(text);
    for (int position = 0; position < length; position += LIBRARY_CHARACTER_BYTES)
    {
        unsigned short pair = *(unsigned short *)&text[position];
        for (int entry = 0; entry < LIBRARY_KANA_COUNT; entry++)
        {
            if (pair == *(unsigned short *)katakana[entry])
            {
                *(unsigned short *)&text[position] = *(unsigned short *)hiragana[entry];
                break;
            }
        }
    }
}

// 0x10005a70 (Script_LibraryBuiltin). Runs one of the script language's library functions: the math functions on
// floats (sin ... log10, _max, _min), rand, abs, the int/float conversions and strcmp. `id` is the id the function was
// registered with (ListBank::InitLibrary), `args` points to the value of each argument and the result goes to
// `bank` (resultType 0 = int, 1 = float). strcmp compares the two texts after turning katakana into hiragana, so a
// script can compare words without caring about the kana kind. Registered as the handler of all 25 library built-ins.
void Script_LibraryBuiltin(int id, ScriptArgument *args, ListBank *bank)
{
    switch (id)
    {
    case LIBRARY_BUILTIN_SIN:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)sin(*args[0].f);
        break;
    case LIBRARY_BUILTIN_COS:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)cos(*args[0].f);
        break;
    case LIBRARY_BUILTIN_TAN:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)tan(*args[0].f);
        break;
    case LIBRARY_BUILTIN_ATAN:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)atan(*args[0].f);
        break;
    case LIBRARY_BUILTIN_ATAN2:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)atan2(*args[0].f, *args[1].f);
        break;
    case LIBRARY_BUILTIN_SQRT:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)sqrt(*args[0].f);
        break;
    case LIBRARY_BUILTIN_RAND:
        bank->resultType = SCRIPT_TYPE_INT;
        *bank->result = FUN_1013f880();
        break;
    case LIBRARY_BUILTIN_ABS:
        bank->resultType = SCRIPT_TYPE_INT;
        *bank->result = abs(*args[0].i);
        break;
    case LIBRARY_BUILTIN_FABS:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)fabs(*args[0].f);
        break;
    case LIBRARY_BUILTIN_ITOF:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)*args[0].i;
        break;
    case LIBRARY_BUILTIN_FTOI:
        bank->resultType = SCRIPT_TYPE_INT;
        *bank->result = (int)*args[0].f;
        break;
    case LIBRARY_BUILTIN_ASIN:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)asin(*args[0].f);
        break;
    case LIBRARY_BUILTIN_ACOS:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)acos(*args[0].f);
        break;
    case LIBRARY_BUILTIN_SINH:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)sinh(*args[0].f);
        break;
    case LIBRARY_BUILTIN_COSH:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)cosh(*args[0].f);
        break;
    case LIBRARY_BUILTIN_TANH:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)tanh(*args[0].f);
        break;
    case LIBRARY_BUILTIN_POW:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)pow(*args[0].f, *args[1].f);
        break;
    case LIBRARY_BUILTIN_CEIL:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)ceil(*args[0].f);
        break;
    case LIBRARY_BUILTIN_FLOOR:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)floor(*args[0].f);
        break;
    case LIBRARY_BUILTIN_EXP:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)exp(*args[0].f);
        break;
    case LIBRARY_BUILTIN_LOG:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)log(*args[0].f);
        break;
    case LIBRARY_BUILTIN_LOG10:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        *(float *)bank->result = (float)log10(*args[0].f);
        break;
    case LIBRARY_BUILTIN_MAX:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        // copies the bits of the larger argument
        *bank->result = *args[0].f < *args[1].f ? *args[1].i : *args[0].i;
        break;
    case LIBRARY_BUILTIN_MIN:
        bank->resultType = SCRIPT_TYPE_FLOAT;
        // copies the bits of the smaller argument
        *bank->result = *args[0].f > *args[1].f ? *args[1].i : *args[0].i;
        break;
    case LIBRARY_BUILTIN_STRCMP:
    {
    char katakana[LIBRARY_KANA_COUNT][4] =
    {
        // ア イ ウ エ オ カ キ ク ケ コ サ シ ス セ ソ -
        "\x83\x41", "\x83\x43", "\x83\x45", "\x83\x47", "\x83\x49", "\x83\x4a", "\x83\x4c", "\x83\x4e", "\x83\x50", "\x83\x52", "\x83\x54", "\x83\x56", "\x83\x58", "\x83\x5a", "\x83\x5c", KANA_FILLER,
        // タ チ ツ テ ト ナ ニ ヌ ネ ノ ハ ヒ フ ヘ ホ -
        "\x83\x5e", "\x83\x60", "\x83\x63", "\x83\x65", "\x83\x67", "\x83\x69", "\x83\x6a", "\x83\x6b", "\x83\x6c", "\x83\x6d", "\x83\x6e", "\x83\x71", "\x83\x74", "\x83\x77", "\x83\x7a", KANA_FILLER,
        // マ ミ ム メ モ ヤ イ ユ イ ヨ ラ リ ル レ ロ ヶ
        "\x83\x7d", "\x83\x7e", "\x83\x80", "\x83\x81", "\x83\x82", "\x83\x84", "\x83\x43", "\x83\x86", "\x83\x43", "\x83\x88", "\x83\x89", "\x83\x8a", "\x83\x8b", "\x83\x8c", "\x83\x8d", "\x83\x96",
        // ワ ヰ ウ ヱ ヲ ン ァ ィ ゥ ェ ォ ャ ュ ョ ヮ ヵ
        "\x83\x8f", "\x83\x90", "\x83\x45", "\x83\x91", "\x83\x92", "\x83\x93", "\x83\x40", "\x83\x42", "\x83\x44", "\x83\x46", "\x83\x48", "\x83\x83", "\x83\x85", "\x83\x87", "\x83\x8e", "\x83\x95",
        // ガ ギ グ ゲ ゴ ザ ジ ズ ゼ ゾ ダ ヂ ヅ デ ド -
        "\x83\x4b", "\x83\x4d", "\x83\x4f", "\x83\x51", "\x83\x53", "\x83\x55", "\x83\x57", "\x83\x59", "\x83\x5b", "\x83\x5d", "\x83\x5f", "\x83\x61", "\x83\x64", "\x83\x66", "\x83\x68", KANA_FILLER,
        // バ ビ ブ ベ ボ パ ピ プ ペ ポ - - - - - -
        "\x83\x6f", "\x83\x72", "\x83\x75", "\x83\x78", "\x83\x7b", "\x83\x70", "\x83\x73", "\x83\x76", "\x83\x79", "\x83\x7c", KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER
    };

    char hiragana[LIBRARY_FOLD_TABLE_SIZE][4] =
    {
        // あ い う え お か き く け こ さ し す せ そ -
        "\x82\xa0", "\x82\xa2", "\x82\xa4", "\x82\xa6", "\x82\xa8", "\x82\xa9", "\x82\xab", "\x82\xad", "\x82\xaf", "\x82\xb1", "\x82\xb3", "\x82\xb5", "\x82\xb7", "\x82\xb9", "\x82\xbb", KANA_FILLER,
        // た ち つ て と な に ぬ ね の は ひ ふ へ ほ -
        "\x82\xbd", "\x82\xbf", "\x82\xc2", "\x82\xc4", "\x82\xc6", "\x82\xc8", "\x82\xc9", "\x82\xca", "\x82\xcb", "\x82\xcc", "\x82\xcd", "\x82\xd0", "\x82\xd3", "\x82\xd6", "\x82\xd9", KANA_FILLER,
        // ま み む め も や い ゆ い よ ら り る れ ろ ヶ
        "\x82\xdc", "\x82\xdd", "\x82\xde", "\x82\xdf", "\x82\xe0", "\x82\xe2", "\x82\xa2", "\x82\xe4", "\x82\xa2", "\x82\xe6", "\x82\xe7", "\x82\xe8", "\x82\xe9", "\x82\xea", "\x82\xeb", "\x83\x96",
        // わ ゐ う ゑ を ん ぁ ぃ ぅ ぇ ぉ ゃ ゅ ょ ゎ ヵ
        "\x82\xed", "\x82\xee", "\x82\xa4", "\x82\xef", "\x82\xf0", "\x82\xf1", "\x82\x9f", "\x82\xa1", "\x82\xa3", "\x82\xa5", "\x82\xa7", "\x82\xe1", "\x82\xe3", "\x82\xe5", "\x82\xec", "\x83\x95",
        // が ぎ ぐ げ ご ざ じ ず ぜ ぞ だ ぢ づ で ど -
        "\x82\xaa", "\x82\xac", "\x82\xae", "\x82\xb0", "\x82\xb2", "\x82\xb4", "\x82\xb6", "\x82\xb8", "\x82\xba", "\x82\xbc", "\x82\xbe", "\x82\xc0", "\x82\xc3", "\x82\xc5", "\x82\xc7", KANA_FILLER,
        // ば び ぶ べ ぼ ぱ ぴ ぷ ぺ ぽ - - - - - -
        "\x82\xce", "\x82\xd1", "\x82\xd4", "\x82\xd7", "\x82\xda", "\x82\xcf", "\x82\xd2", "\x82\xd5", "\x82\xd8", "\x82\xdb", KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER,
        // - - - - - - - - - - - - - - - -
        KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER, KANA_FILLER
    };
        char leftText[LIBRARY_TEXT_SIZE];
        char rightText[LIBRARY_TEXT_SIZE];
        strcpy(leftText, args[0].text);
        strcpy(rightText, args[1].text);
        FoldKatakana(leftText, katakana, hiragana);
        FoldKatakana(rightText, katakana, hiragana);
        bank->resultType = SCRIPT_TYPE_INT;
        *bank->result = strcmp(leftText, rightText);
        break;
    }
    }
}
