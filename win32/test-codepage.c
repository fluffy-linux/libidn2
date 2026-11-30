/* test-codepage.c - check the locale functions for several code pages
   Copyright (C) 2026 Christopher Meng

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

#include <config.h>

#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#include <idn2.h>

struct tv
{
  const wchar_t *locale;
  const char *local;		/* domain name in the locale's encoding */
  const char *ascii;		/* the same as A-labels */
  int lookup_rc;		/* expected result of LOCAL to ASCII */
  int decode_rc;		/* expected result of ASCII to LOCAL */
};

static const struct tv tv[] = {
  /* Here the encoding is the ANSI code page, which can be any, but all of
     them are supersets of ASCII. */
  {L"C", "cicku.example", "cicku.example", IDN2_OK, IDN2_OK},
  /* <U+00E7>icku */
  {L".1252", "\xe7icku.example", "xn--icku-zoa.example", IDN2_OK, IDN2_OK},
  /* <U+043F><U+0440><U+0438><U+043C><U+0435><U+0440> */
  {L".1251", "\xef\xf0\xe8\xec\xe5\xf0", "xn--e1afmkfd", IDN2_OK, IDN2_OK},
  /* <U+65E5><U+672C><U+8A9E>, the second byte of a character can be ASCII */
  {L".932", "\x93\xfa\x96\x7b\x8c\xea.jp", "xn--wgv71a119e.jp",
   IDN2_OK, IDN2_OK},
  /* cicku.<U+53F0><U+7063> */
  {L".950", "cicku.\xa5\x78\xc6\x57", "cicku.xn--kpry57d", IDN2_OK, IDN2_OK},
  /* <U+00E7>icku.<U+53F0><U+7063> */
  {L".UTF8", "\xc3\xa7icku.\xe5\x8f\xb0\xe7\x81\xa3",
   "xn--icku-zoa.xn--kpry57d", IDN2_OK, IDN2_OK},
#ifndef HAVE_LIBUNISTRING	/* its locale_charset() crashes with this one */
  /* the same in GB 18030, which needs four bytes for U+00E7 */
  {L".54936", "\x81\x30\x8a\x34icku.\xcc\xa8\x9e\xb3",
   "xn--icku-zoa.xn--kpry57d", IDN2_OK, IDN2_OK},
#endif

  /* Invalid input: an incomplete character, and a string that is not UTF-8. */
  {L".932", "\x93", NULL, IDN2_ICONV_FAIL, 0},
  {L".UTF8", "\xe7icku.example", NULL, IDN2_ICONV_FAIL, 0},

  /* Output that the encoding lacks. In particular this must not become
     "a" from U+0101 or "cicku.example" from U+00E7. */
  {L".1252", NULL, "xn--wgv71a119e.jp", 0, IDN2_ENCODING_ERROR},
  {L".1252", NULL, "xn--yda", 0, IDN2_ENCODING_ERROR},
  {L".1251", NULL, "xn--icku-zoa.example", 0, IDN2_ENCODING_ERROR},
};

static int error_count = 0;

/* The messages have the index of the test vector and not its locale, because
   printing a wide string fails in the GB 18030 locale. */
static void
check (const struct tv *t, const char *function, int rc, int expected_rc,
       char *out, const char *expected)
{
  if (rc != expected_rc)
    {
      printf ("tv[%d]: %s returned %s, expected %s\n", (int) (t - tv),
	      function, idn2_strerror_name (rc),
	      idn2_strerror_name (expected_rc));
      error_count++;
    }
  else if (rc == IDN2_OK && strcmp (out, expected) != 0)
    {
      printf ("tv[%d]: %s returned '%s', expected '%s'\n", (int) (t - tv),
	      function, out, expected);
      error_count++;
    }

  if (rc == IDN2_OK)
    idn2_free (out);
}

int
main (void)
{
  size_t i;

  for (i = 0; i < sizeof tv / sizeof tv[0]; i++)
    {
      const struct tv *t = &tv[i];
      char *out = NULL;
      int rc;

      /* With setlocale() GB 18030 does not work. */
      if (!_wsetlocale (LC_ALL, t->locale))
	{
	  printf ("tv[%d]: _wsetlocale failed\n", (int) i);
	  error_count++;
	  continue;
	}

      if (t->local)
	{
	  rc = idn2_lookup_ul (t->local, &out, 0);
	  check (t, "idn2_lookup_ul", rc, t->lookup_rc, out, t->ascii);

	  /* This takes one label only. */
	  if (!strchr (t->local, '.'))
	    {
	      rc = idn2_register_ul (t->local, NULL, &out, 0);
	      check (t, "idn2_register_ul", rc, t->lookup_rc, out, t->ascii);
	    }
	}

      if (t->ascii)
	{
	  rc = idn2_to_unicode_8zlz (t->ascii, &out, 0);
	  check (t, "idn2_to_unicode_8zlz", rc, t->decode_rc, out, t->local);

	  rc = idn2_to_unicode_lzlz (t->ascii, &out, 0);
	  check (t, "idn2_to_unicode_lzlz", rc, t->decode_rc, out, t->local);
	}
    }

  printf ("error_count: %d\n", error_count);

  return !!error_count;
}
