/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */

#ifndef	__CE_ACCESS_CONTEXT_ROUTINES_H__
#define	__CE_ACCESS_CONTEXT_ROUTINES_H__

#include <extcode.h>
#include <CalcExpress.h>

#include <RsrcManager\RsrcManager.h>

// >>> #CE_4.0.4 2026-12-10
#define	WINDOWS_IGNORE_PACKING_MISMATCH
#include <windows.h>
// <<< #CE_4.0.4 2026-12-10

// =================================================================
// 	lock/unlock CE Instance Context via the Resource Access Manager.
// =================================================================
#define	_CEContext_Lock(ip)				cersamg(cermCmd_LockRsrc,		(__cersamg_RsrcHeader*)ip,	CE_CONTEXT_SIGNATURE)
#define	_CEContext_Unlock(ip)			cersamg(cermCmd_FreeRsrc,		(__cersamg_RsrcHeader*)ip,	CE_CONTEXT_SIGNATURE)
#define	_CEContext_UnlockReliable(ip)	cersamg(cermCmd_FreeReliable,	(__cersamg_RsrcHeader*)ip,	CE_CONTEXT_SIGNATURE)
#define	_CEContext_Check(ip)			cersamg(cermCmd_CheckRsrc,		(__cersamg_RsrcHeader*)ip,	CE_CONTEXT_SIGNATURE)
//#define	_CEContext_Abort(ip)			cersamg(cermCmd_SetAsyncMsg,	(__cersamg_RsrcHeader*)ip,	CE_CONTEXT_SIGNATURE)

// >>> #CE_4.0.3 2026-11-22
// ========================================================================
// lock/unlock for asynchronous access to the CE Instance Context
// used to synchronize with the instance destroy function (CEKernel_Context_Destroy)
// ========================================================================
extern	SRWLOCK		_CE_AsyncAcc_SRWLock;
#define	_CE_ASYNCACC_LOCK_SHARED()		AcquireSRWLockShared(&_CE_AsyncAcc_SRWLock)
#define	_CE_ASYNCACC_LOCK_EXCLUSIVE()	AcquireSRWLockExclusive(&_CE_AsyncAcc_SRWLock)
#define	_CE_ASYNCACC_UNLOCK_SHARED()	ReleaseSRWLockShared(&_CE_AsyncAcc_SRWLock)
#define	_CE_ASYNCACC_UNLOCK_EXCLUSIVE()	ReleaseSRWLockExclusive(&_CE_AsyncAcc_SRWLock)
// <<< #CE_4.0.3 2026-11-22

// ===============================================================
//	verifies a pointer to context
// ===============================================================
__inline MgErr __CECheckReference( _CE_Instance *ip )
{
//	if ( DSCheckPtr(ip))						return mZoneErr;	// DSCheckPtr() verifies the pointer for the zero value only
//	if (ip->signature != CE_CONTEXT_SIGNATURE)	return mZoneErr;
	if (!ip || (ip->signature != CE_CONTEXT_SIGNATURE))
		return mZoneErr;
	return noErr;
}


#endif
