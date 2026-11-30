/* uniconv.c - locale encoding conversions using the Windows API
   Copyright (C) 2026 Christopher Meng

   Libidn2 is free software: you can redistribute it and/or modify it
   under the terms of either:

     * the GNU Lesser General Public License as published by the Free
       Software Foundation; either version 3 of the License, or (at
       your option) any later version.

   or

     * the GNU General Public License as published by the Free
       Software Foundation; either version 2 of the License, or (at
       your option) any later version.

   or both in parallel, as here.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
   GNU General Public License for more details.

   You should have received copies of the GNU General Public License and
   the GNU Lesser General Public License along with this program. If
   not, see <http://www.gnu.org/licenses/>.
*/

/* The part of uniconv.h that libidn2 uses. gnulib implements it on top
   of iconv, which Windows does not have, and without iconv it only
   converts from and to UTF-8. That would make functions such as
   idn2_lookup_ul() fail for every other code page, even for ASCII
   input, so convert with the Windows API instead. */

#include <config.h>

#include <errno.h>		/* errno */
#include <locale.h>		/* ___lc_codepage_func */
#include <stdio.h>		/* sprintf */
#include <stdlib.h>		/* malloc, free, strtoul */
#include <string.h>		/* strcmp, strcpy, strncmp */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define CP_GB18030 54936

#include <uniconv.h>

/* Return the encoding of LC_CTYPE, as "UTF-8" or as "CP" followed by the
   code page number. In the "C" locale, which has no code page, that is
   the encoding of the narrow (ANSI) Windows API, as in gnulib. */
const char *
locale_charset (void)
{
  static char result[sizeof "CP4294967295"];
  char buf[sizeof result];
  unsigned codepage = ___lc_codepage_func ();

  if (codepage == 0)
    codepage = GetACP ();

  if (codepage == CP_UTF8)
    return "UTF-8";

  /* Every thread stores the same string, unless the locale changes. */
  sprintf (buf, "CP%u", codepage);
  return strcpy (result, buf);
}

/* Return the code page for an encoding name from locale_charset(). For
   any other name return one that does not exist, so that the conversion
   fails. */
static UINT
codepage_from_name (const char *name)
{
  if (strcmp (name, "UTF-8") == 0)
    return CP_UTF8;

  if (strncmp (name, "CP", 2) == 0)
    return strtoul (name + 2, NULL, 10);

  return (UINT) - 1;
}

/* Set errno after a failed conversion. */
static void
set_errno (void)
{
  errno = GetLastError () == ERROR_NO_UNICODE_TRANSLATION ? EILSEQ : EINVAL;
}

/* Convert between two code pages, going through UTF-16. Return a
   malloc'ed string, or NULL with errno set. Input that is invalid, or
   that the target encoding cannot represent exactly, is an error. */
static char *
convert (const char *string, UINT from, UINT to)
{
  /* By default Windows replaces U+0101 with 'a' if the code page lacks it,
     which would result in another domain name. UTF-8 and GB 18030 can
     represent everything, and support neither the flag nor LOSSY. */
  bool lossless = to == CP_UTF8 || to == CP_GB18030;
  DWORD flags = lossless ? WC_ERR_INVALID_CHARS : WC_NO_BEST_FIT_CHARS;
  BOOL lossy = FALSE;
  WCHAR *wide;
  char *result = NULL;
  int len;

  len = MultiByteToWideChar (from, MB_ERR_INVALID_CHARS, string, -1, NULL, 0);
  if (len == 0)
    {
      set_errno ();
      return NULL;
    }

  wide = (WCHAR *) malloc (len * sizeof (WCHAR));
  if (wide == NULL)
    {
      errno = ENOMEM;
      return NULL;
    }

  MultiByteToWideChar (from, MB_ERR_INVALID_CHARS, string, -1, wide, len);

  len = WideCharToMultiByte (to, flags, wide, -1, NULL, 0, NULL,
			     lossless ? NULL : &lossy);
  if (len == 0)
    set_errno ();
  else if (lossy)
    errno = EILSEQ;
  else
    {
      result = (char *) malloc (len);
      if (result == NULL)
	errno = ENOMEM;
      else
	WideCharToMultiByte (to, flags, wide, -1, result, len, NULL, NULL);
    }

  free (wide);

  return result;
}

/* HANDLER is ignored in both functions, libidn2 only passes
   iconveh_error. */

uint8_t *
u8_strconv_from_encoding (const char *string, const char *fromcode,
			  enum iconv_ilseq_handler handler)
{
  (void) handler;

  return (uint8_t *) convert (string, codepage_from_name (fromcode), CP_UTF8);
}

char *
u8_strconv_to_encoding (const uint8_t *string, const char *tocode,
			enum iconv_ilseq_handler handler)
{
  (void) handler;

  return convert ((const char *) string, CP_UTF8,
		  codepage_from_name (tocode));
}
