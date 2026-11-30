/* config.h - configuration for the native Windows build, see Makefile.msvc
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

/* The autotools build generates this file. Here it only has to cover
   the library, its tests, and the few gnulib files that Makefile.msvc
   compiles, for a compiler and a C runtime that are known. */

#ifndef LIBIDN2_WIN32_CONFIG_H
# define LIBIDN2_WIN32_CONFIG_H

/* gnulib's libc-config.h defines __inline as nothing, and with that the
   C runtime's headers define functions that the runtime has as well.
   Including the headers here first avoids that. */
# include <ctype.h>
# include <string.h>

# include <stdbool.h>
# include <stddef.h>
# include <stdint.h>
# include <stdio.h>

/* What gnulib's configure tests would find out. */

# define HAVE_INLINE 1

/* unistr.h only declares the functions whose gnulib module is in use. */
# define GNULIB_UNISTR_U8_MBTOUC 1
# define GNULIB_UNISTR_U8_MBTOUCR 1
# define GNULIB_UNISTR_U8_MBTOUC_UNSAFE 1
# define GNULIB_UNISTR_U8_UCTOMB 1
# define GNULIB_UNISTR_U32_MBTOUC_UNSAFE 1
# define GNULIB_UNISTR_U32_UCTOMB 1

/* What gnulib adds to every config.h. The attributes are only hints to
   the compiler, so it is safe to drop them. */

# define _GL_CONFIG_H_INCLUDED 1

# define _GL_CMP(n1, n2) (((n1) > (n2)) - ((n1) < (n2)))
# define _GL_UNNAMED(id) unnamed_##id

# define _GL_INLINE static __inline
# define _GL_INLINE_HEADER_BEGIN
# define _GL_INLINE_HEADER_END

# define _GL_ATTRIBUTE_CONST
# define _GL_ATTRIBUTE_DEALLOC(function, pos)
# define _GL_ATTRIBUTE_DEALLOC_FREE
# define _GL_ATTRIBUTE_FALLTHROUGH ((void) 0)
# define _GL_ATTRIBUTE_FORMAT_PRINTF_STANDARD(formatstring, first)
# define _GL_ATTRIBUTE_MALLOC
# define _GL_ATTRIBUTE_NONSTRING
# define _GL_ATTRIBUTE_PURE
# define _GL_ATTRIBUTE_SENTINEL(pos)

/* What the C runtime lacks. The functions without a body here are
   compiled from gnulib. */

typedef ptrdiff_t ssize_t;
# define SSIZE_MAX PTRDIFF_MAX

extern int strverscmp (const char *s1, const char *s2);
extern ssize_t getdelim (char **lineptr, size_t *n, int delimiter,
			 FILE * stream);
extern ssize_t getline (char **lineptr, size_t *n, FILE * stream);

static __inline char *
strchrnul (const char *s, int c)
{
  while (*s && *s != (char) c)
    s++;

  return (char *) s;
}

#endif /* LIBIDN2_WIN32_CONFIG_H */
