/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */

#ifndef	__CSE_InstanceAccess_H__
#define	__CSE_InstanceAccess_H__

#include <CSE.h>
#include <RsrcManager.h>

// >>> #CE_4.0.4 2026-12-10
#define	WINDOWS_IGNORE_PACKING_MISMATCH
#include <windows.h>
// <<< #CE_4.0.4 2026-12-10

// =====================================================================
// lock/unlock the CSE Instance Context via the Resource Access Manager.
// =====================================================================
#define	CSE_Context_Lock(ip)			cersamg(cermCmd_LockRsrc,		(__cersamg_RsrcHeader*)ip,	CSE_CONTEXT_SIGNATURE)
#define	CSE_Context_Unlock(ip)			cersamg(cermCmd_FreeRsrc,		(__cersamg_RsrcHeader*)ip,	CSE_CONTEXT_SIGNATURE)
#define	CSE_Context_UnlockReliable(ip)	cersamg(cermCmd_FreeReliable,	(__cersamg_RsrcHeader*)ip,	CSE_CONTEXT_SIGNATURE)
#define	CSE_Context_Check(ip)			cersamg(cermCmd_CheckRsrc,		(__cersamg_RsrcHeader*)ip,	CSE_CONTEXT_SIGNATURE)
//#define	CSE_Context_Abort(ip)			cersamg(cermCmd_SetAsyncMsg,	(__cersamg_RsrcHeader*)ip,	CSE_CONTEXT_SIGNATURE)

// >>> #CE_4.0.3 2026-11-22
// ========================================================================
// lock/unlock for asynchronous access to the CSE Instance Context
// used to synchronize with the instance destroy function (CSE_InstDestroy)
// ========================================================================
extern	SRWLOCK		CSE_AsyncAcc_SRWLock;
#define	CSE_ASYNCACC_LOCK_SHARED()		AcquireSRWLockShared(&CSE_AsyncAcc_SRWLock)
#define	CSE_ASYNCACC_LOCK_EXCLUSIVE()	AcquireSRWLockExclusive(&CSE_AsyncAcc_SRWLock)
#define	CSE_ASYNCACC_UNLOCK_SHARED()	ReleaseSRWLockShared(&CSE_AsyncAcc_SRWLock)
#define	CSE_ASYNCACC_UNLOCK_EXCLUSIVE()	ReleaseSRWLockExclusive(&CSE_AsyncAcc_SRWLock)
// <<< #CE_4.0.3 2026-11-22

#endif
