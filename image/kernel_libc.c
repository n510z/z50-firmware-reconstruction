/*
 * Reconstruction project — Nikon Z50 C2.60.
 * image/kernel_libc.c — minimal replacement of the sysmgr layer for the
 * bare-metal T-Kernel 2.0 port (z50a15):
 *   - SYSCONF/DEVCONF parser (faithful port of getcfn from
 *     kernel/sysmgr/src/system.c, T-License 2.0)
 *   - internal allocator (sys/imalloc.h contract)
 *   - T-Monitor minimum (tm_putstring/tm_monitor) on the model UART.
 */
#include <basic.h>
#include <tk/typedef.h>
#include <tk/errno.h>
#include <sys/sysinfo.h>
#include <sys/imalloc.h>
#include <libstr.h>
#include <tkdev_conf.h>

IMPORT UB SYSCONF[];
IMPORT UB DEVCONF[];

/* ---------------- official parser (system.c) ---------------- */

LOCAL CONST UB* search_conf( CONST UB *cp, CONST UB *name )
{
	size_t		len = STRLEN((char*)name);
	CONST UB	*p;

	while ( *cp != '\0' ) {
		if ( *cp == name[0] ) {
			for ( p = cp; *p > ' ' && *p != '#'; ++p ) {
				;
			}
			if ( (size_t)(p - cp) == len && MEMCMP(cp, name, len) == 0 ) {
				return cp; /* Found */
			}
		}

		/* Next */
		while ( *cp != '\0' && *cp++ != '\n' ) {
			;
		}
	}

	return NULL;
}

LOCAL CONST UB* skip_next( CONST UB *p )
{
	UB	c;

	while ( (c = *p) > ' ' && c != '#' ) {
		++p;
	}

	while ( (c = *p) != '\0' ) {
		if ( c == '\n' || c == '#' ) {
			break;
		}
		if ( c > ' ' ) {
			return p;
		}
		p++;
	}

	return NULL;
}

/*
 * Get system information (numeric values) - official contract.
 * Called directly from T-Kernel/OS, including before task start.
 */
EXPORT INT _tk_get_cfn( CONST UB *name, INT *val, INT max )
{
	CONST UB	*p;
	INT		v, n;

	p = search_conf(SYSCONF, name);
	if ( p == NULL ) {
		p = search_conf(DEVCONF, name);
	}
	if ( p == NULL ) {
		return E_NOEXS;
	}

	n = 0;
	while ( (p = skip_next(p)) != NULL ) {
		v = 0;
		{	/* STRTOUL without libc: hex/dec */
			UINT base = 10;
			CONST UB *q = p;
			if ( q[0] == '0' && (q[1] == 'x' || q[1] == 'X') ) {
				base = 16; q += 2;
			}
			while ( *q != '\0' && *q != '\n' && *q != ' ' && *q != '\t' ) {
				INT d;
				if ( *q >= '0' && *q <= '9' ) d = *q - '0';
				else if ( base == 16 && *q >= 'a' && *q <= 'f' ) d = *q - 'a' + 10;
				else if ( base == 16 && *q >= 'A' && *q <= 'F' ) d = *q - 'A' + 10;
				else break;
				v = (INT)(v * base + d);
				q++;
			}
			p = q;
		}
		if ( max-- > 0 ) {
			*val++ = v;
		}
		n++;
	}

	return n;
}

/* ---------------- kernel internal allocator ---------------- */

IMPORT UW __bss_end[];

#define IMEM_BASE	((UW)__bss_end + 0x1000)
#define IMEM_END	(0xc3600000u)

LOCAL UW imem_ptr = 0;

EXPORT void* Imalloc( size_t size )
{
	UW	p;

	if ( imem_ptr == 0 ) imem_ptr = IMEM_BASE;
	size = (size + 7u) & ~7u;
	if ( imem_ptr + size >= IMEM_END ) return NULL;
	p = imem_ptr;
	imem_ptr += size;
	return (void*)p;
}

EXPORT void* Icalloc( size_t nmemb, size_t size )
{
	void	*p = Imalloc(nmemb * size);
	if ( p != NULL ) {
		UW	*q = (UW*)p;
		UW	n = ((nmemb * size) + 7) / 4;
		while ( n-- ) *q++ = 0;
	}
	return p;
}

EXPORT void Ifree( void *ptr )
{
	(void)ptr;	/* bump allocator: memory is not returned (sufficient
			   for kernel services at our object counts) */
}

EXPORT void* Ialloc( size_t size )
{
	return Imalloc(size);
}
EXPORT void* IallocAw( size_t size )
{
	return Imalloc(size);
}
EXPORT void* IAmalloc( size_t size, UINT attr )
{
	(void)attr;
	return Imalloc(size);
}
EXPORT void IAfree( void *ptr, UINT attr )
{
	(void)ptr; (void)attr;
}

/* ---------------- T-Monitor minimum ---------------- */

EXPORT void tm_putstring( CONST UB *buff )
{
	UART_ENABLE();
	while ( *buff != '\0' ) {
		UART_PUTCHAR(*buff++);
	}
}

EXPORT void tm_monitor( void )
{
	for ( ;; ) {
		Asm("wfi");
	}
}

/* DispProgress - sysinit; bare-metal: no-op */
EXPORT void DispProgress( W n )
{
	(void)n;
}
