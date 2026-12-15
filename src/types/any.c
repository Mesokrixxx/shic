#include "shic/types/any.h"
#include "shic/error/error.h"
#include "shic/math/util.h"
#include <ctype.h>

static AnyKind getIntegerType(u64 value) {
	if (value > INT64_MAX)
		return ANY_U64;
	else if (value > UINT32_MAX)
		return ANY_I64;
	else if (value > INT32_MAX)
		return ANY_U32;
	else if (value > UINT16_MAX)
		return ANY_I32;
	else if (value > INT16_MAX)
		return ANY_U16;
	else if (value > UINT8_MAX)
		return ANY_I16;
	else if (value > INT8_MAX)
		return ANY_U8;
	return ANY_I8;
}

bool any_isSignedInt(const Any any) {
	return any.kind >= ANY_I8 && any.kind <= ANY_I64;
}

bool any_isUnsignedInt(const Any any) {
	return any.kind >= ANY_U8 && any.kind <= ANY_U64;
}

bool any_isInteger(const Any any) {
	return any_isSignedInt(any) || any_isUnsignedInt(any);
}

bool any_isDecimal(const Any any) {
	return any.kind == ANY_F32 || any.kind == ANY_F64;
}

bool any_isNumber(const Any any) {
	return any_isInteger(any) || any_isDecimal(any);
}

u64 any_numberBitWidth(const Any any) {
	switch (any.kind) {
		case (ANY_BOOL): return 1;
		
		case (ANY_CHAR):
		case (ANY_I8):
		case (ANY_U8): return 8;

		case (ANY_I16):
		case (ANY_U16): return 16;

		case (ANY_F32):
		case (ANY_I32):
		case (ANY_U32): return 32;

		case (ANY_F64):
		case (ANY_I64):
		case (ANY_U64): return 64;

		default:
			error_set("unsupported kind");
			return 0;
	}
}

#define any_numberGet(t, a) ({ \
		typeof(a) _a = (a); \
		_a.kind == ANY_BOOL ? (t)_a.boolean \
			: _a.kind == ANY_CHAR ? (t)_a.c \
			: any_isSignedInt(_a) ? (t)_a.signedInt \
			: any_isUnsignedInt(_a) ? (t)_a.unsignedInt \
			: (t)_a.decimal; \
	})

Any any_numberCast(const Any any, AnyKind kind) {
	if (any.kind == kind)
		return any;
	
	if (!any_isNumber(any) && any.kind != ANY_BOOL && any.kind != ANY_CHAR) {
		error_set("source kind is not numeric");
		return (Any){ .kind = ANY_UNKNOWN };
	}

	Any ret = { .kind = kind };
	switch (kind) {
		case (ANY_BOOL): ret.boolean = any_numberGet(bool, any); break ;
		case (ANY_CHAR): ret.c = any_numberGet(char, any); break ;
		
		case (ANY_I8): ret.signedInt = any_numberGet(i8, any); break ;
		case (ANY_I16): ret.signedInt = any_numberGet(i16, any); break ;
		case (ANY_I32): ret.signedInt = any_numberGet(i32, any); break ;
		case (ANY_I64): ret.signedInt = any_numberGet(i64, any); break ;
	
		case (ANY_U8): ret.unsignedInt = any_numberGet(u8, any); break ;
		case (ANY_U16): ret.unsignedInt = any_numberGet(u16, any); break ;
		case (ANY_U32): ret.unsignedInt = any_numberGet(u32, any); break ;
		case (ANY_U64): ret.unsignedInt = any_numberGet(u64, any); break ;
	
		case (ANY_F32): ret.decimal = any_numberGet(f32, any); break ;
		case (ANY_F64): ret.decimal = any_numberGet(f64, any); break ;

		default:
			error_set("unsupported target kind");
			return (Any){ .kind = ANY_UNKNOWN };
	}
	return ret;
}

StringView any_kindSV(const Any any) {
	const StringView ANYKIND_DISPLAYS[] = {
#define X(enum) [CONCAT(ANY_, enum)] = STRINGVIEW(#enum),
		_ANYKIND_LIST(X)
#undef X
	};

	return ANYKIND_DISPLAYS[any.kind];
}

Any _any_parseNumberImpl(const char *cstr, const char **endptr) {
	const u8 values[UINT8_MAX + 1] = {
		['0'] = 0, ['1'] = 1, ['2'] = 2, ['3'] = 3, ['4'] = 4, ['5'] = 5,
		['6'] = 6, ['7'] = 7, ['8'] = 8, ['9'] = 9, ['a'] = 10, ['b'] = 11,
		['c'] = 12, ['d'] = 13, ['e'] = 14, ['f'] = 15
	};
	
	Any value = { .kind = ANY_UNKNOWN };
	bool foundDot = *cstr == '.';
	i64 fractionDigits = 0;
	i64 exponent = 0;
	u8 base = 0;

	u64 i = foundDot;
	if (cstr[i] == '0') {
		if (cstr[i + 1] == 'x')
			base = 16;
		else if (cstr[i + 1] == 'b')
			base = 2;
		else if (cstr[i + 1] == 'o')
		 	base = 8;	
		if (base)
			i += 2;
	}

	if (!base)
		base = 10;

	while (true) {
		char c = cstr[i];
		if (c == '.') {
			if (foundDot) {
				error_set("found dot when already precised before");
				value.kind = ANY_UNKNOWN;
				goto end;
			}
			foundDot = true;
			i++;
			continue ;
		}

		u8 val = values[(u8)c];
		if ((!val && c != '0') || val >= base)
			break ;

		value.unsignedInt = value.unsignedInt * base + val;
		if (foundDot)
			fractionDigits++;
		i++;
	}

	if (!foundDot)
		value.kind = getIntegerType(value.unsignedInt);
	else
		value.kind = ANY_F64;

	if (cstr[i] == 'e') {
		i++;
		
		bool neg = false;
		if (cstr[i] == '-' || cstr[i] == '+') {
			neg = cstr[i] == '-';
			i++;
		}

		while (true) {
			char c = cstr[i];
			if (!isdigit(c))
				break ;
			exponent = exponent * 10 + c - '0';
			i++;
		}

		if (neg)
			exponent = -exponent;
		value.kind = ANY_F64;
	}
	
	if (value.kind == ANY_F64)
		value.decimal = value.unsignedInt * math_pow10(exponent) * math_pow10(-fractionDigits);

	if (cstr[i] == 'f') {
		if (any_isInteger(value))
			value.decimal = value.unsignedInt;
		value.kind = ANY_F32;
		i++;
	}

	else if (cstr[i] == 'u') {
		if (any_isDecimal(value)) {
			error_set("unsigned suffix for decimal number is invalid");
			value.kind = ANY_UNKNOWN;
			goto end;
		}
		if (any_isSignedInt(value))
			value.kind += 4;
		i++;
	}

end:
	if (endptr)
		*endptr = cstr + i;
	return value;
}

