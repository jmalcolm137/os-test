/*
 * Copyright (c) 2025 Jonas 'Sortie' Termansen.
 *
 * Permission to use, copy, modify, and distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 * posix-parse.c
 * Parse POSIX html header definitions into machine readable data.
 */

#include <ctype.h>
#include <err.h>
#include <regex.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef COLOR
#define DEBUG_COLOR "\e[91m"
#define WARNING_COLOR "\e[92m"
#define OUTPUT_COLOR "\e[93m"
#define END_COLOR "\e[m"
#else
#define DEBUG_COLOR "//"
#define WARNING_COLOR "// "
#define OUTPUT_COLOR ""
#define END_COLOR ""
#endif

static size_t skipped = 0;
static size_t total = 0;

bool try_regex(const char** input, const char* regex)
{
	if ( regex[0] != '^' )
	{
		fprintf(stderr, "bad: %s\n", regex);
		abort();
	}
	regex_t re;
	if ( regcomp(&re, regex, REG_EXTENDED) )
		err(1, "regcomp: %s", regex);
	regmatch_t match;
	bool result = false;
	if ( !regexec(&re, *input, 1, &match, 0) )
	{
#ifdef DEBUG
		printf(DEBUG_COLOR "%.*s" END_COLOR "\n", match.rm_eo, *input);
		printf(DEBUG_COLOR "%s" END_COLOR "\n", regex);
#endif
		result = true;
		*input += match.rm_eo;
	}
	regfree(&re);
	return result;
}

bool try_regex_match(const char** input, const char* regex, char** match_ptr)
{
	if ( regex[0] != '^' )
	{
		printf("bad: %s", regex);
		abort();
	}
	regex_t re;
	if ( regcomp(&re, regex, REG_EXTENDED) )
		err(1, "regcomp: %s", regex);
	regmatch_t match[2];
	bool result = false;
	if ( !regexec(&re, *input, 2, match, 0) )
	{
#ifdef DEBUG
		printf(DEBUG_COLOR "%.*s" END_COLOR "\n", match[0].rm_eo, *input);
		printf(DEBUG_COLOR "%s" END_COLOR "\n", regex);
#endif
		result = true;
		free(*match_ptr);
		if ( !(*match_ptr = strndup(*input + match[1].rm_so,
		                            match[1].rm_eo - match[1].rm_so)) )
			err(1, "malloc");
		*input += match[0].rm_eo;
	}
	regfree(&re);
	return result;
}

void skip_sentence(const char** input_ptr)
{
	const char* input = *input_ptr;
#ifdef DEBUG
	const char* skipped = input;
#endif
	size_t depth = 0;
	size_t inside = 0;
	while ( *input )
	{
		char c = *input++;
		if ( c == '<' && *input != '/' )
			depth++;
		else if ( c == '<' && *input == '/' )
			depth--;
		if ( c == '<' )
			inside++;
		if ( c == '>' )
			inside--;
		if ( !depth && !inside && (c == '.' || c == ':') )
			break;
	}
#ifdef DEBUG
	printf(DEBUG_COLOR "%.*s" END_COLOR "\n", (int) (input - skipped), skipped);
#endif
	*input_ptr = input;
}

void parse(const char* input, const char* path)
{
	total += strlen(input);
	enum state
	{
		STATE_HEAD,
		STATE_SYNOPSIS,
		STATE_DESCRIPTION,
		STATE_OTHER,
	} state = STATE_HEAD;
	char* header = NULL;
	char* match = NULL;
	bool in_b = false;
	bool in_i = false;
	bool in_p = false;
	bool in_dd = false;
	bool in_dl = false;
	bool in_dt = false;
	bool in_tt = false;
	bool in_div = false;
	bool in_pre = false;
	bool in_ul = false;
	size_t in_blockquote = 0;
	bool in_shall_define = false;
	bool in_following_colon = false;
	bool in_following_colon_any = false;
	bool in_following = false;
	bool in_struct_members = false;
	bool in_union_members = false;
	bool in_definitions = false;
	bool in_functions = false;
	bool in_variables = false;
	bool in_enum = false;
	bool in_br_definitions = false;
	bool ignore_dl = false;
	while ( *input )
	{
		if ( isspace((unsigned char) *input) )
			input++;
		else if ( try_regex(&input, "^&nbsp;") )
			;
		else if ( try_regex(&input, "^<p>The characteristics of floating types are defined in terms of a model.*even if the type format includes representations of subnormal numbers\\. *</dd> *</dl>") )
			;
		else if ( try_regex(&input, "^<h4 class=\"mansect\">.*SYNOPSIS</h4>") )
			state = STATE_SYNOPSIS;
		else if ( try_regex(&input, "^<h4 class=\"mansect\">.*DESCRIPTION</h4>") )
			state = STATE_DESCRIPTION;
		else if ( try_regex(&input, "^<h4 class=\"mansect\">.*</h4>") )
			state = STATE_OTHER;
		else if ( try_regex(&input, "^<h5> *<a +[^>]*> *</a>[^<]*</h5>") )
			;
		else if ( try_regex(&input, "^<hr>") )
			;
		else if ( try_regex(&input, "^<div class=\"box\"><em>The following sections are informative.</em></div>") )
			break;
		else if ( !in_ul && try_regex(&input, "^<ul( [^>]*)?>") )
			in_ul = true;
		else if ( in_ul && try_regex(&input, "^</ul>") )
			in_ul = false;
		else if ( !in_b && try_regex(&input, "^<b( [^>]*)?>") )
			in_b = true;
		else if ( in_b && try_regex(&input, "^</b>") )
			in_b = false;
		else if ( !in_i && try_regex(&input, "^<i( [^>]*)?>") )
			in_i = true;
		else if ( in_i && try_regex(&input, "^</i>") )
			in_i = false;
		else if ( !in_p && try_regex(&input, "^<p( [^>]*)?>") )
			in_p = true;
		else if ( in_p && try_regex(&input, "^</p>") )
		{
			in_p = false, in_shall_define = false, in_following_colon = false;
			if ( in_following_colon_any )
				in_following = false;
			if ( in_br_definitions )
				in_following = false, in_following_colon = false,
				in_following_colon_any = false, in_br_definitions = false;
		}
		// TODO: Nested <dd> in termios.h.
		else if ( !in_dd && try_regex(&input, "^<dd( [^>]*)?>") )
			in_dd = true;
		else if ( in_dd && try_regex(&input, "^</dd>") )
			in_dd = false;
		else if ( !in_dl && try_regex(&input, "^<dl( [^>]*)?>") )
		{
			if ( !in_following )
				printf(WARNING_COLOR "warning: dl without recognized following type: %s" END_COLOR "\n", path);
			in_dl = true;
		}
		else if ( in_dl && try_regex(&input, "^</dl>") )
			in_dl = false, in_following = false, in_following_colon = false,
			in_following_colon_any = false, ignore_dl = false;
		else if ( !in_dt && try_regex(&input, "^<dt( [^>]*)?>") )
			in_dt = true;
		else if ( in_dt && try_regex(&input, "^</dt>") )
			in_dt = false;
		else if ( !in_tt && try_regex(&input, "^<tt( [^>]*)?>") )
			in_tt = true;
		else if ( in_tt && try_regex(&input, "^</tt>") )
			in_tt = false;
		else if ( !in_div && try_regex(&input, "^<div( [^>]*)?>") )
			in_div = true;
		else if ( in_div && try_regex(&input, "^</div>") )
			in_div = false;
		else if ( !in_pre && try_regex(&input, "^<pre( [^>]*)?>") )
			in_pre = true;
		else if ( in_pre && try_regex(&input, "^</pre>") )
			in_pre = false, in_struct_members = false, in_union_members = false,
			in_definitions = false, in_functions = false, in_variables = false,
			in_enum = false;
		else if ( try_regex(&input, "^<blockquote( [^>]*)?>") )
			in_blockquote++;
		else if ( in_blockquote && try_regex(&input, "^</blockquote>") )
			in_blockquote--;
		else if ( try_regex(&input, "^<basefont size=\"[0-9]+\">") )
			;
		else if ( try_regex(&input, "^<div class=\"box\"><em>The following sections are informative.</em></div>") )
			break;
		else if ( try_regex(&input, "^Some of the functionality described on this reference page extends the ISO&nbsp;C standard\\. .* to enable the visibility of these symbols in this header\\.") )
			;
		else if ( try_regex(&input, "^(Some of the|The) functionality described on this reference page (extends|is aligned with) the ISO&nbsp;C standard\\. Any conflict between the requirements described here and the ISO&nbsp;C standard is unintentional\\. This volume of POSIX.1-.... defers to the ISO&nbsp;C standard\\.") )
			;
		else if ( try_regex(&input, "^Implementations shall not define the macro __STDC_NO_COMPLEX__.*need not provide this header nor support any of its facilities\\.") )
			;
		else if ( try_regex_match(&input, "^<sup> *\\[ *<a +href= *\"javascript:open_code\\('[^']*'\\)\"> *([^<]+) *</a> *\\] *</sup> *<img +src= *\"\\.\\./images/opt-start\\.gif\" +alt= *\"\\[Option Start\\]\" +border= *\"0\">", &match) )
			printf(OUTPUT_COLOR  "[%s]" END_COLOR "\n", match);
		else if ( try_regex(&input, "^<img +src= *\"\\.\\./images/opt-end\\.gif\" +alt= *\"\\[Option End\\]\" +border= *\"0\">") )
			printf(OUTPUT_COLOR  "[Option End]" END_COLOR "\n");
		else if ( state == STATE_SYNOPSIS &&
		          try_regex_match(&input, "^#include &lt;([^&]*\\.h)&gt;", &header) )
			printf(OUTPUT_COLOR  "#include <%s>" END_COLOR "\n", header);
		else if ( in_p && try_regex(&input, "^The <i>&lt;(regex|stdarg|termios|sys/stat|unistd|wordexp)\\.h&gt;</i> header (shall contain|defines miscellaneous|shall define the (structures and symbolic constants|structure of the data))") )
			skip_sentence(&input);
		else if ( in_p && try_regex(&input, "^(and|It|(The|In addition, the) <i>&lt;[^&]*\\.h&gt;</i> header) (shall |may )?(also )?(define|declare|provide|contain)s? ") )
			in_shall_define = true;
		else if ( in_shall_define && in_b &&
		          try_regex_match(&input, "^([^<]+)", &match) )
			printf(OUTPUT_COLOR  "definition of %s" END_COLOR "\n", match);
		else if ( in_p && try_regex(&input, "^(If any of the following symbolic constants are not defined in the|If the following symbolic constants are defined in the)") )
		{
			printf(OUTPUT_COLOR  "following as optional" END_COLOR "\n");
			skip_sentence(&input);
		}
		// TODO: _POSIX_V[78] constants are optional.
		else if ( !in_shall_define && try_regex(&input, "^and the structure") )
		{
			in_shall_define = true;
			printf(OUTPUT_COLOR  "as structure" END_COLOR "\n");
		}
		// NOTE: Options for definitions can be declared inside <dd>. But only
		//       if the whole definition is covered in it. There may be multiple
		//       overlapping clauses, e.g. see TMP_MAX. Also there may be a
		//       nested dd inside the options.
		// TODO: Be careful if dd happens without in_following.
		else if ( in_dd && try_regex_match(&input, "^([^<]+)", &match) )
			;
		else if ( in_dt &&
		          try_regex(&input, "^Note:") )
			;
		else if ( in_dt && try_regex_match(&input, "^\\{?([^<}]+(\\(( *,? *(<i>)?[^<,]+(</i>)?)*\\))?)\\}?", &match) )
		{
			if ( !ignore_dl )
			{
				for ( size_t i = 0; match[i]; i++ )
				{
					if ( !strncmp(match + i, "<i>", 3) )
					{
						memmove(match+i, match+i+3, strlen(match+i+3)+1);
						i--;
					}
					else if ( !strncmp(match + i, "</i>", 4) )
					{
						memmove(match+i, match+i+4, strlen(match+i+4)+1);
						i--;
					}
				}
				printf(OUTPUT_COLOR  "definition of %s" END_COLOR "\n", match);
			}
		}
		else if ( in_following && !in_dl &&
		          try_regex_match(&input, "^<br> *([a-zA-Z0-9_]+)", &match) )
		{
			in_br_definitions = true;
			printf(OUTPUT_COLOR  "definition of %s" END_COLOR "\n", match);
		}
		else if ( try_regex(&input, "^<br>") )
			;
		else if ( in_shall_define && try_regex(&input, "^a special locale object descriptor used by the <a +href= *\"[^\"]*\"><i>duplocale</i>\\(\\)</a> and <a +href= *\"[^\"]*\"><i>uselocale</i>\\(\\)</a> functions") )
			;
		else if ( in_shall_define && try_regex(&input, "^which is used in getting and setting the attributes of a message queue") )
			;
		else if ( in_shall_define && try_regex(&input, "^, which is returned by <a +href= *\"[^\"]*\"><i>times</i>\\(\\)</a>") )
			;
		else if ( in_shall_define && try_regex(&input, "^, which shall be:</p> *<ul> *<li> *<p>Large enough to accommodate all supported protocol-specific address structures</p> *</li> *<li> *<p>Aligned at an appropriate boundary so that pointers to it can be cast as pointers to protocol-specific address structures and used to access the fields of those structures without alignment problems</p> *</li> *</ul> *<p>The <b>sockaddr_storage</b> structure") )
			;
		else if ( in_shall_define && try_regex(&input, "^symbolic constants for file modes for use as values of <b>mode_t</b>") )
		{
			// TODO: All the S_ symbolic constants (maybe not the macros, presumably) from <sys/stat.h> are required here.
		}
		else if ( in_shall_define && try_regex(&input, "^symbolic names for <i>st_mode</i> and the file type test macros") )
		{
			// TODO: All the S_ symbolic constants and macros from <sys/stat.h> are required here.
		}
		else if ( in_shall_define && try_regex(&input, "^as the[^.:]*") )
			;
		else if ( in_shall_define && try_regex(&input, "^the structures and symbolic constants") )
			in_shall_define = false;
		else if ( in_shall_define && try_regex(&input, "^following socket types \\(see XSH <a +href= *\"[^\"]*\"><i>2.10.6 Socket Types</i></a>\\) as symbolic constants with distinct values:") )
		{
			in_following = true;
			in_definitions = true;
			in_shall_define = false;
		}
		else if ( in_shall_define && try_regex(&input, "^the ") )
			;
		else if ( in_shall_define && try_regex(&input, "^, ") )
			;
		else if ( in_shall_define && try_regex(&input, "^and ") )
			;
		else if ( in_shall_define && try_regex(&input, "^for ") )
			;
		else if ( in_shall_define && try_regex(&input, "^a ") )
			;
		else if ( in_shall_define && try_regex(&input, "^values ") )
			;
		else if ( in_shall_define && try_regex(&input, "^used in") )
		{
			skip_sentence(&input);
			in_shall_define = false;
		}
		else if ( in_shall_define && try_regex(&input, "^used ") )
			;
		else if ( in_shall_define && try_regex(&input, "^each ") )
			;
		else if ( in_shall_define && try_regex(&input, "^of ") )
			;
		else if ( in_shall_define && try_regex(&input, "^at ") )
			;
		else if ( in_shall_define && try_regex(&input, "^least ") )
			;
		else if ( in_shall_define && try_regex(&input, "^structure types?") )
			printf(OUTPUT_COLOR  "as structure typedef" END_COLOR "\n");
		else if ( in_shall_define && try_regex(&input, "^(as )?(a )?(struct|structures?)") )
			printf(OUTPUT_COLOR  "as structure" END_COLOR "\n");
		else if ( in_shall_define && try_regex(&input, "^(as complete object )?types?( through <b>typedef</b>)?") )
			printf(OUTPUT_COLOR  "as type" END_COLOR "\n");
		else if ( in_shall_define && try_regex(&input, "^as the function pointer type <b>[^>]+</b>") )
			printf(OUTPUT_COLOR  "as type" END_COLOR "\n");
		else if ( in_shall_define && try_regex(&input, "^(as a )?(un)?signed integer type") )
			printf(OUTPUT_COLOR  "as type" END_COLOR "\n");
		else if ( in_shall_define && try_regex(&input, "^unions?") )
			printf(OUTPUT_COLOR  "as union" END_COLOR "\n");
		else if ( in_shall_define && try_regex(&input, "^definitions?") )
			printf(OUTPUT_COLOR  "as definition" END_COLOR "\n");
		else if ( in_shall_define && try_regex(&input, "^macros?") )
			printf(OUTPUT_COLOR  "as macro" END_COLOR "\n");
		else if ( in_shall_define && try_regex(&input, "^symbolic constants?") )
			printf(OUTPUT_COLOR  "as symbolic constant" END_COLOR "\n");
		else if ( in_shall_define && try_regex(&input, "^(enumeration constants?|as enumeration data types?)") )
			printf(OUTPUT_COLOR  "as enumeration constant" END_COLOR "\n");
		else if ( in_shall_define && try_regex(&input, "^(an ?)enumeration types?") )
			printf(OUTPUT_COLOR  "as enumeration" END_COLOR "\n");
		else if ( in_shall_define && try_regex(&input, "^((which|that|which shall include the scheduling parameters required for implementation of each supported scheduling policy. This structure) )?shall include (at least ?)the following members?[.:]") )
		{
			in_struct_members = true;
			in_shall_define = false;
		}
		else if ( in_struct_members && in_pre && in_tt &&
		          (try_regex_match(&input, "^([^<]+\\[</tt><i>[^>]*</i><tt>\\])", &match) ||
		           try_regex_match(&input, "^([^<\n]+)", &match)) )
		{
			for ( size_t i = 0; match[i]; i++ )
			{
				if ( !strncmp(match + i, "</tt><i>", 8) ||
				     !strncmp(match + i, "</i><tt>", 8) )
				{
					memmove(match+i, match+i+8, strlen(match+i+8)+1);
					i--;
				}
			}
			printf(OUTPUT_COLOR  "structure member: %s" END_COLOR "\n", match);
		}
		else if ( in_struct_members && in_pre && !in_tt &&
		          try_regex_match(&input, "^([^<]+)", &match) )
		{
			//printf(OUTPUT_COLOR  "structure member description: %s" END_COLOR "\n", match);
		}
		else if ( in_union_members && in_pre && in_tt &&
		          try_regex_match(&input, "^([^<\n]+)", &match) )
			printf(OUTPUT_COLOR  "union member: %s" END_COLOR "\n", match);
		else if ( in_union_members && in_pre && !in_tt &&
		          try_regex_match(&input, "^([^<]+)", &match) )
		{
			//printf(OUTPUT_COLOR  "union member description: %s" END_COLOR "\n", match);
		}
		else if ( in_following && in_pre && !in_tt &&
		          try_regex_match(&input, "^([a-zA-Z_][a-zA-Z_0-9]*)", &match) )
			printf(OUTPUT_COLOR  "definition of: %s" END_COLOR "\n", match);
		else if ( in_following && in_p && !in_pre && !in_tt &&
		          try_regex_match(&input, "^(PTHREAD_NULL)", &match) )
			printf(OUTPUT_COLOR  "definition of: %s" END_COLOR "\n", match);
		else if ( in_shall_define &&
		          try_regex(&input, "^\\(?as +(described|defined) +in +<a( [^>]*)?> *<i> *(&lt;)?\\)? *") )
		{
			if ( !try_regex_match(&input, "^([^<& ]+)", &match) )
				abort();
			printf(OUTPUT_COLOR  "as described in: %s" END_COLOR "\n", match);
			if ( !try_regex(&input, "^ *(&gt;)? *</i> *</a>( +header)?\\)?") )
				abort();
		}
		else if ( in_shall_define && try_regex(&input, "^\\.") )
			in_shall_define = false;
		else if ( in_shall_define && try_regex(&input, "^which shall include (at least )?the following members:") )
			in_struct_members = true;
		else if ( in_shall_define && try_regex(&input, "^at least the") )
			;
		else if ( in_shall_define && try_regex(&input, "^which shall expand to a modifiable lvalue of type <b>int</b> and thread local storage duration. If the macro definition is suppressed in order to access an actual object, or a program defines an identifier with the name <i>errno</i>, the behavior is undefined.") )
			;
		else if ( in_shall_define && try_regex(&input, "^describing a file lock. It shall include the following members:") )
			in_struct_members = true;
		// TODO: Refactor parsing following out as its own object.
		else if ( in_shall_define && try_regex(&input, "^(following (as )?(eleven )?(values?|macros?|symbolic constants?|compile-time constant expressions?)|through type definitions as follows|following as described)") )
		{
			printf(OUTPUT_COLOR  "following as definition" END_COLOR "\n");
			in_following = true;
			if ( !strncmp(input - strlen("through type definitions as follows"),
			             "through type definitions as follows",
			              strlen("through type definitions as follows")) )
				in_enum = true;
			else
				in_definitions = true;
			in_shall_define = false;
			if ( try_regex(&input, "^ if and only if the implementation supports") )
			{
				printf(OUTPUT_COLOR  "following as optional" END_COLOR "\n");
			}
#ifdef DEBUG
			const char* skipped = input;
#endif
			size_t depth = 0;
			size_t inside = 0;
			in_following_colon = false;
			while ( *input )
			{
				char c = *input++;
				if ( c == '<' && *input != '/' )
					depth++;
				else if ( c == '<' && *input == '/' )
					depth--;
				if ( c == '<' )
					inside++;
				if ( c == '>' )
					inside--;
				if ( !depth && !inside )
				{
					in_following_colon = c == ':';
					if ( c == '.' || c == ':' )
						break;
				}
			}
#ifdef DEBUG
			printf(DEBUG_COLOR "%.*s" END_COLOR "\n", (int) (input - skipped), skipped);
#endif
		}
		else if ( in_shall_define && try_regex(&input, "^following (types?|data types?)[^:.]*:") )
		{
			printf(OUTPUT_COLOR  "following as type" END_COLOR "\n");
			in_following = true;
		}
		else if ( in_shall_define && try_regex(&input, "^(following as|following external) variables?:") )
		{
			printf(OUTPUT_COLOR  "following as variables" END_COLOR "\n");
			in_variables = true;
		}
		else if ( in_shall_define && try_regex(&input, "^representing a locale object") )
			;
		else if ( try_regex(&input, "^(If defined, its value|The values?) (shall be (distinct|unique|bitwise-distinct))?( and )?shall be suitable for use in <b>#if</b> preprocessing directives[.,:]") )
			printf(OUTPUT_COLOR  "usable in #if" END_COLOR "\n");
		else if ( try_regex(&input, "^The values? (shall be (distinct|unique|bitwise-distinct))[.,:]") )
			;
		else if ( in_shall_define && try_regex_match(&input, "^a declaration or definition for <i>([a-zA-Z0-9_]+)</i>\\. The <i>[a-zA-Z0-9_]+</i> symbol shall expand to an expression of type <b>int</b>\\. It is unspecified whether <i>[a-zA-Z0-9_]+</i> is a macro or an identifier declared with external linkage, and whether or not it is a modifiable lvalue\\. If a macro definition is suppressed in order to access an actual object, or a program defines an identifier with the name <i>[a-zA-Z0-9_]+</i>, the behavior is undefined\\.", &match) )
		{
			printf(OUTPUT_COLOR  "definition of int %s" END_COLOR "\n", match);
			printf(OUTPUT_COLOR  "as variable or macro" END_COLOR "\n");
		}
		else if ( in_shall_define && try_regex(&input, "^(with|that can|which|in the) ") )
		{
			skip_sentence(&input);
			in_shall_define = false;
		}
		else if ( (in_shall_define || in_following_colon) && !in_b &&
		          (try_regex_match(&input, "^<a +href= *\"[^\"]*\"><i>([^<]*)</i>\\(\\)</a>", &match) ||
		           try_regex_match(&input, "^\\{?([a-zA-Z0-9_]+)\\}?", &match)) )
		{
			printf(OUTPUT_COLOR  "definition of %s" END_COLOR "\n", match);
			if ( in_following_colon )
				in_following_colon_any = true;
		}
		else if ( try_regex_match(&input, "^The <b>([^>]+)</b> union shall be defined as:", &match) )
		{
			printf(OUTPUT_COLOR  "definition of %s" END_COLOR "\n", match);
			printf(OUTPUT_COLOR  "as union" END_COLOR "\n");
			in_following = true;
			in_union_members = true;
		}
		else if ( try_regex(&input, "^The following (shall|may) be declared as (a function|functions) and may also be defined as (a macro|macros)[.:]") )
		{
			printf(OUTPUT_COLOR  "following as function and may be macro" END_COLOR "\n");
			in_functions = true;
		}
		else if ( try_regex(&input, "^(A function prototype|Function prototypes) shall be provided\\.") )
			printf(OUTPUT_COLOR  "with prototype" END_COLOR "\n");
		else if ( try_regex(&input, "^The following (shall|may) be declared as (a function|functions), (or )?defined as (a macro|macros), or both[.:]") )
		{
			printf(OUTPUT_COLOR  "following as function or macro or both" END_COLOR "\n");
			in_functions = true;
		}
		else if ( try_regex(&input, "^The following (shall|may) be defined as (a macro|macros)[.:]") )
		{
			printf(OUTPUT_COLOR  "following as definition" END_COLOR "\n");
			in_definitions = true;
		}
		else if ( try_regex_match(&input, "^The following (optional )?macros?", &match) )
		{
			printf(OUTPUT_COLOR  "following as definition" END_COLOR "\n");
			if ( match && !strcmp(match, "optional ") )
				printf(OUTPUT_COLOR  "following as optional" END_COLOR "\n");
			in_following = true;
			skip_sentence(&input);
		}
		else if ( try_regex(&input, "^If functions are declared, function prototypes shall be provided\\.") )
			printf(OUTPUT_COLOR  "with prototype if function" END_COLOR "\n");
		else if ( try_regex(&input, "^Function prototypes shall be provided for use with ISO&nbsp;C standard compilers\\.") )
			;
		// TODO: dprintf doesn't end with a semicolon, but does have an option end after it.
		else if ( in_pre && in_tt && in_functions && try_regex_match(&input, "^([^<;]+)[;\n]", &match) )
			printf(OUTPUT_COLOR  "function: %s" END_COLOR "\n", match);
		else if ( in_pre && !in_tt && in_functions && try_regex_match(&input, "^<a +href= *\"[^\"]*\"><i>([^<(]+)</i>\\(\\)</a>", &match) )
			printf(OUTPUT_COLOR  "function: %s" END_COLOR "\n", match);
		else if ( in_pre && in_tt && in_definitions && try_regex_match(&input, "^([^<;]+)[;\n]", &match) )
			printf(OUTPUT_COLOR  "definition: %s" END_COLOR "\n", match);
		else if ( in_pre && !in_tt && in_definitions && try_regex_match(&input, "^<a +href= *\"[^\"]*\"><i>([^<(]+)</i>\\(\\)</a>", &match) )
			printf(OUTPUT_COLOR  "definition: %s" END_COLOR "\n", match);
		else if ( in_pre && in_tt && in_enum && try_regex_match(&input, "^([^<;]+);", &match) )
			printf(OUTPUT_COLOR  "enum: %s" END_COLOR "\n", match);
		else if ( in_pre && in_tt && in_variables && try_regex_match(&input, "^([^<;]+)[;\n]", &match) )
			printf(OUTPUT_COLOR  "variable: %s" END_COLOR "\n", match);
		else if ( try_regex_match(&input, "^The tag <b>([^<]+)</b> shall be declared as naming an incomplete structure type", &match) )
		{
			printf(OUTPUT_COLOR  "definition of %s" END_COLOR "\n", match);
			printf(OUTPUT_COLOR  "as structure" END_COLOR "\n");
			printf(OUTPUT_COLOR  "as incomplete" END_COLOR "\n");
			if ( try_regex_match(&input, "^, the contents of which are described in the +<a [^>]*><i>&lt;([^&]*)&gt;</i></a> header\\.", &match) )
					printf(OUTPUT_COLOR  "as described in: %s" END_COLOR "\n", match);
		}
		else if ( try_regex_match(&input, "^The type <b>([^>]+)</b> shall be defined as an enumeration type whose possible values shall include at least the following:", &match) )
		{
			printf(OUTPUT_COLOR  "enum: %s" END_COLOR "\n", match);
			while ( try_regex_match(&input, "^ *([a-zA-Z0-9_]+)", &match) )
				printf(OUTPUT_COLOR  "enum member: %s" END_COLOR "\n", match);
		}
		else if ( try_regex_match(&input, "^The type <b>([^>]+)</b> shall be defined to be the same type", &match) )
		{
			printf(OUTPUT_COLOR  "type: %s" END_COLOR "\n", match);
			skip_sentence(&input);
		}
		else if ( try_regex_match(&input, "^The <i>([^>]+)</i> symbol shall expand to an expression of type ", &match) )
		{
			char* type = NULL;
			if ( !try_regex_match(&input, "^<b>([^>]+)</b>.", &type) )
				abort();
			printf(OUTPUT_COLOR  "expression: %s %s" END_COLOR "\n", type, match);
			free(type);
		}
		else if ( in_p &&
		          (try_regex_match(&input, "^Inclusion of the <i>&lt;[^&]*\\.h&gt;</i> header (may|shall)( also)? make( visible)?( all)? symbols (from|defined in)( the)?( headers?)?", &match) ||
		           try_regex_match(&input, "^Inclusion of <i>&lt;[^&]*\\.h&gt;</i> (may|shall)( also)? make( visible)?( all)? symbols (from|defined in)( the)?( headers?)?", &match) ||
		           try_regex_match(&input, "^In addition, the <i>&lt;[^&]*\\.h&gt;</i> header (may|shall) include the ", &match)) )
		{
			bool shall = !strcmp(match, "shall");
#ifdef DEBUG
			const char* skipped = input;
#endif
			while ( *input )
			{
				if ( *input == ' ' || *input == ',' )
					input++;
				else if ( *input == '.' )
				{
					input++;
					break;
				}
				else if ( try_regex_match(&input, "^<a +[^>]*> *<i> *&lt; *([^&]*\\.h) *&gt; *</i> *</a>( +headers?)?( +visible)?", &match) )
					printf(OUTPUT_COLOR  "%s include: %s" END_COLOR "\n", shall ? "shall" : "may", match);
				else if ( try_regex(&input, "^and")  )
					;
				else if ( try_regex(&input, "^header")  )
					;
				else
					break;
			}
#ifdef DEBUG
			printf(DEBUG_COLOR "%.*s" END_COLOR "\n", (int) (input - skipped), skipped);
#endif
		}
		else if ( try_regex(&input, "^The following symbolic constants, if defined in <i>&lt;unistd\\.h&gt;</i>.*for further information about the conformance requirements of these three categories of support\\.") )
		{
			printf(OUTPUT_COLOR  "following as definition" END_COLOR "\n");
			in_following = true;
		}
		else if ( try_regex(&input, "^In addition, a macro to set the bits for all categories set shall be defined:") )
		{
			printf(OUTPUT_COLOR  "following as definition" END_COLOR "\n");
			in_following = true;
			in_following_colon = true;
			in_following_colon_any = false;
		}
		else if ( try_regex(&input, "^The <b>sched_param</b> structure defined in <i>&lt;sched.h&gt;</i> shall include the following members in addition to those specified above:") )
		{
			in_following = true;
			in_struct_members = true;
		}
		else if ( try_regex(&input, "^The default actions are as follows:") )
			ignore_dl = true;
		else if ( try_regex(&input, "^The following symbolic constants are reserved for compatibility with Issue [0-9]+:") )
		{
			printf(OUTPUT_COLOR  "following as definition" END_COLOR "\n");
			in_following = true;
		}
		// TODO: <netinet/in.h> "The htonl(), htons(), ntohl(), and ntohs() functions shall be available as described in <arpa/inet.h>."
		else if ( state == STATE_DESCRIPTION && !in_dd )
		{
			if ( in_shall_define )
			{
				printf("/* shall define ??? */");
				in_shall_define = false;
			}
			const char* old_input = input;
			printf("\t// ");
			if ( *input != '\n' )
				putchar(*input++);
			while ( *input != '\n' && *input != '<' && *input != '.' )
				putchar(*input++);
			if ( *input == '.' )
				putchar(*input++);
			if ( *input == '\n' )
				input++;
			printf("\n");
			skipped += input - old_input;
		}
		else
		{
			if ( *input == '<' )
				input++;
			while ( *input && *input != '<' )
				input++;
		}
	}
	free(match);
}

void parse_path(const char* path)
{
	FILE* fp = fopen(path, "r");
	if ( !fp )
		err(1, "%s", path);
	char* input = NULL;
	size_t input_size = 0;
	if ( getdelim(&input, &input_size, 0, fp) < 0 )
		err(1, "getdelim: %s", path);
	bool in_pre = false;
	size_t o = 0;
	size_t input_length = strlen(input);
	size_t paren = 0;
	size_t tag = 0;
	bool had_newline = false;
	for ( size_t i = 0; i < input_length; i++ )
	{
		if ( !strncmp(input + i, "<pre>", 5) )
			in_pre = true, had_newline = false, paren = 0, tag = 0;
		else if ( !strncmp(input + i, "</pre>", 6) )
			in_pre = false;
		char c = input[i];
		if ( in_pre && c == '(' )
			paren++;
		else if ( in_pre && paren && c == ')' )
			paren--;
		if ( in_pre && c == '<' )
			tag++;
		else if ( in_pre && tag && c == '>' )
			tag--;
		if ( (!in_pre || paren || tag) && c == '\n' )
		{
			had_newline = true;
			c = ' ';
		}
		else if ( c == '\n' )
			had_newline = false;
		if ( had_newline && o && input[o-1] == ' ' && c == ' ' )
			continue;
		input[o++] = c;
	}
	input[o] = '\0';
	parse(input, path);
	free(input);
	fclose(fp);
}

int main(int argc, char* argv[])
{
	for ( int i = 1; i < argc; i++ )
		parse_path(argv[i]);
	printf("// skipped=%zu total=%zu\n", skipped, total);
	return 0;
}
