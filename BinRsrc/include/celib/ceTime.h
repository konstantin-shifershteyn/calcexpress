/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */

#ifndef __ceTime_H__
#define __ceTime_H__

#include <extcode.h>

#define	WINDOWS_IGNORE_PACKING_MISMATCH
#include <windows.h>


#ifdef __cplusplus
extern "C" {
#endif

// >>> #CE_4.0.4-r2 2026-12-18 : REVAMPED

// =============================================
//	Milliseconds Timer function
// =============================================

//#define	MillisecsTimer()	MilliSecs()			// call the LV function, it's slower but has 1 ms resolution
//#define	MillisecsTimer()	GetTickCount()		// call the System function, it works faster than LV's MilliSecs() but 16 ms resolution

// --------------------------------------------
// Returns the LabVIEW milliseconds timer value
// Uses thread-local caching with a fast system-time check to minimize calls to MilliSecs()
__forceinline	uInt32	MillisecsTimer()
{
	static	__declspec(thread)	uInt32		ms = 0;
	static	__declspec(thread)	ULONGLONG	tm = 0;

	ULARGE_INTEGER li;
	GetSystemTimeAsFileTime((FILETIME*)&li);		// it's very fast function
	if (li.QuadPart == tm)
		return ms;
	tm = li.QuadPart;
	return (ms = MilliSecs());		// remember and return value of the LabVIEW MilliSecs() function
}

// =============================================
//	Timestamp functions
// =============================================

#define	WIN_TO_LV_EPOCH_OFFSET_100NS	95616288000000000ULL	// 9561628800 * 10000000
#define	NS100_TO_SEC_MULTIPLIER			0.0000001				// 1.0/10000000.0

// ---------------------------------------------
// Returns the current time as a LabVIEW timestamp in seconds (DBL representation)
__forceinline	float64 __GetTime_Labview_DBL()
{
	ULARGE_INTEGER li;

	// Get system UTC time (fastest API for standard resolution)
	GetSystemTimeAsFileTime((FILETIME*)&li);
	//GetSystemTimePreciseAsFileTime((FILETIME*)&li);

	// Perform integer math before converting to float
	// This avoids high-precision division penalties
	return (float64)(li.QuadPart - WIN_TO_LV_EPOCH_OFFSET_100NS) * NS100_TO_SEC_MULTIPLIER;
}

// ---------------------------------------------
// Retrieves the current time as the LabVIEW millisecond timer and timestamp in seconds (DBL representation).
// Uses thread-local caching to minimize overhead. Safe for NULL output pointers.
// Returns TRUE if the underlying system time updated since the last call, FALSE otherwise.
__forceinline	Bool32	__GetTime_MS_TS(uInt32 *pms, float64 *pts)
{
	static	__declspec(thread)	ULONGLONG	tm = 0;
	static	__declspec(thread)	uInt32		ms = 0;
	static	__declspec(thread)	float64		ts = 0.0;

	ULARGE_INTEGER	li;
	Bool32			changed;
	GetSystemTimeAsFileTime((FILETIME*)&li);
	if (changed = (li.QuadPart != tm)) {
		tm = li.QuadPart;
		ms = MilliSecs();
		ts = (float64)(li.QuadPart - WIN_TO_LV_EPOCH_OFFSET_100NS) * NS100_TO_SEC_MULTIPLIER;
	}
	if (pms)	*pms = ms;
	if (pts)	*pts = ts;
	return changed;
}
#undef	WIN_TO_LV_EPOCH_OFFSET_100NS
#undef	NS100_TO_SEC_MULTIPLIER

// <<< #CE_4.0.4-r2 2026-12-18


#ifdef __cplusplus
}
#endif

#endif
