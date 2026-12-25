/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */

#ifndef __VM_ENGINE_H__
#define __VM_ENGINE_H__

#include <extcode.h>

#include <VarMan.h>
#include <VHistory.h>

#include <VMEngine_Constants.h>

// >>> #CE_4.0.4 2026-12-10
#define	WINDOWS_IGNORE_PACKING_MISMATCH
#include <windows.h>
// <<< #CE_4.0.4 2026-12-10


// declared in VarMan.h :
//MgErr	__cdecl	varman_Initializing(void);
//MgErr	__cdecl	varman_Finalizing(void);


// incomplete types (type patterns)
// ----------------------------------
typedef	struct	_var_rec	*___pVarRec;	// pointer to variable record
typedef	struct	_alias_rec	*___pAliasRec;	// pointer to alias record

// ---------------------------------------
// Тип описывает элемент списка алиасов
// Alias Record (an element of Alias List)
// ---------------------------------------
typedef	struct	_alias_rec {
	___pAliasRec	lnkHashList;	// *pointer* to the next alias in a hash list
	LStrHandle		name;			// alias name
	___pVarRec		var;			// *pointer* to variable record
	int32			vcIndex;		// index in VC Table
} _AliasRecord, *_AliasHashTable;
STATIC_ASSERT_PNT_BYTES_SIZE(_AliasRecord);
// -----------------------------

// ---------------------------------------
// Variable Resord (an element of the Variable List)
// ---------------------------------------
// >>> #CE_4.0.4 2026-12-13
typedef struct	_var_rec {
// >>> #CE_4.0.4 2026-12-10
	__declspec(align(64))
	SRWLOCK			srw_lock;	// SRW Lock for the variable
	Bool32			deleted;	// TRUE is the variable was deleted
	uInt32			delRefMS;	// timestamp (in ticks) used to destroy deleted variables
	__declspec(align(8))
// <<< #CE_4.0.4 2026-12-10
	___pVarRec		link;		// *pointer* to the next variable in a list
	LStrHandle		name;		// variable name
	char			*namePnt;	// Used to speed up searching var names.	[#CE_3.1.0 2026-08-18]
	uInt32			nameLen;	// Used to speed up searching var names.	[#CE_3.1.0 2026-08-18]
//	uInt32			__pad2__;
	int32			vchandle;	//									[#CE_4.0.4 2026-12-15]
	_pVHistory		hist;		// *pointer* to variable history descriptor
	_AliasRecord	*alias;		// *pointer* to alias record
	LStrHandle		attrib;		// an attribute (can be NULL)		[CE261 18-10-2008]
	//--
	uInt32			creatorID;	// a creator ID						[#CE_3.1.0-r6 2026-09-19]
	uInt32			createMS;	// millisecs of the creation		[#CE_3.1.0-r6 2026-09-19]
	float64			createTS;	// timestamp of the creation		[#CE_3.1.0-r6 2026-09-19]

	__declspec(align(64))
	_VarInfo		inf;		// variable info
	uInt32			writerID;	// an writer ID						[#CE_3.0.7 2026-07-23]
	uInt32			__pad_3__;
	uInt32			writeCnt;	// incremental writing counter		[#CE_3.1.0-r6 2026-09-17]
	uInt32			writeMS;	// millisecs of the last writing	[#CE_3.1.0-r6 2026-09-17]
	float64			writeTS;	// timestamp of the last writing	[#CE_3.1.0-r6 2026-09-17]
} _VarRecord;
//STATIC_ASSERT_64_BYTES_OFFSET(_VarRecord, __64__);
// <<< #CE_4.0.4 2026-12-13
STATIC_ASSERT_PNT_BYTES_OFFSET(_VarRecord, hist);
STATIC_ASSERT_PNT_BYTES_SIZE(_VarRecord);


// >>> #CE_3.1.0 2025-08-18
// ----------------------------------------
// The datatype describes an element of the variables HashTable
//#define	VAR_ARRAY_SIZE	8	// >>> #CE_3.1.0 2026-09-16 : DEPRECATED : no much speed benefits observed, but big impact on memory use
#define	VAR_ARRAY_SIZE	0
typedef struct {
	_VarRecord	*vlist;						// dynamic variable list (pointer to the first variable)
#if (VAR_ARRAY_SIZE > 0)
	_VarRecord	varray[VAR_ARRAY_SIZE];		// static variable array	[#CE_3.1.0 2026-08-18]
#endif
}  _HashTableRec;
// <<< #CE_3.1.0 2025-08-18

// ----------------------------------------
// Тип описывает элемент таблицы контекстов
// Variable Context data
// ----------------------------------------
typedef struct {
	int32			key;
	int32			LifeTime;					// declared context's lifetime (not handled by VM)
	size_t			ownerID;					// >>> #CE_4.0.4-r2 2026-12-18
	_HashTableRec	hktbl[VAR_HASH_TABLE_SIZE];	// HashTable	[#CE_3.1.0 2026-08-18]
	LStrHandle		Creator;					// name of VI created context (not handled by VM)
	LStrHandle		vcName;						// name of context
//	int32			reserved;
	int32			misc[CNTX_MISC_FIELDS];		// miscellaneous fields
} _CTableEl;
STATIC_ASSERT_PNT_BYTES_OFFSET(_CTableEl,hktbl);
STATIC_ASSERT_PNT_BYTES_SIZE(_CTableEl);

// --------------------------------
// Context Table (= Array of Variable Contexts)
// --------------------------------
typedef struct {
	int32		dimSize;
	_CTableEl	data[1];
} _CTable;
STATIC_ASSERT_PNT_BYTES_OFFSET(_CTable,data);
STATIC_ASSERT_PNT_BYTES_SIZE(_CTable);

typedef _CTable **_CTableHandle;
//typedef	_CTable	 *_CTablePtr;		// >>> #CE_3.0.2 2026-06-18

// -----------------------------------------------
// Used for parsing Variable_Name/Alias: [name][=alias])
// -----------------------------------------------
typedef struct {
	Bool32	flgName;	// sign: valid name
	char	*pntName;	// pointer to the name
	int32	lenName;	// name length
	Bool32	flgAlias;	// sign: valid alias
	char	*pntAlias;	// pointer to the alias
	int32	lenAlias;	// alias length
} _NameAliasInfo;


// #################################################################################################
// >>> #CE_4.0.4 2026-12-10
// >>> #CE_3.0.2 2026-06-08
//#define	WINDOWS_IGNORE_PACKING_MISMATCH
//#include <windows.h>
//--
extern	SRWLOCK		vm_SRWLock;		// SRW Lock for "global" VarMan operations like creating/deleting VC, vars, etc.
//-- Macros to operate on SRW Lock
#define	VARMAN_LOCK_CREATE()		InitializeSRWLock(&vm_SRWLock)
#define	VARMAN_LOCK_DELETE()		// no function
#define	VARMAN_LOCK_SHARED()		AcquireSRWLockShared(&vm_SRWLock)
#define	VARMAN_LOCK_EXCLUSIVE()		AcquireSRWLockExclusive(&vm_SRWLock)
#define	VARMAN_UNLOCK_SHARED()		ReleaseSRWLockShared(&vm_SRWLock)
#define	VARMAN_UNLOCK_EXCLUSIVE()	ReleaseSRWLockExclusive(&vm_SRWLock)
/*
extern	CRITICAL_SECTION	ctblLock;	//  'CriticalSection' for cooperative access to VarMan operations
//-- Macros to operate on CriticalSection
#define	VARMAN_LOCK_CREATE()		InitializeCriticalSection(&ctblLock)
#define	VARMAN_LOCK_DELETE()		DeleteCriticalSection(&ctblLock)
#define	VARMAN_LOCK_SHARED()		EnterCriticalSection(&ctblLock)
#define	VARMAN_LOCK_EXCLUSIVE()		EnterCriticalSection(&ctblLock)
#define	VARMAN_UNLOCK_SHARED()		LeaveCriticalSection(&ctblLock)
#define	VARMAN_UNLOCK_EXCLUSIVE()	LeaveCriticalSection(&ctblLock)
*/
// <<< #CE_3.0.2 2026-06-08
// <<< #CE_4.0.4 2026-12-10

////////////////////////////////////////////////////////////////

extern	_VarRecord		*vm_DelVarList;	// global list of deleted variables (pending for destroy) [#CE_4.0.4 2026-12-15]

// >>> #CE_4.0.4 2026-12-10
#pragma warning (push)
#pragma warning (disable: 26110)	// MS Code Analyser can't understand the idea
// Lock access to a variable (exclusive or shared)
__forceinline void	VARMAN_LOCK_VARIABLE(_VarRecord *vp, Bool32 exclusive)
{
	if (exclusive)	AcquireSRWLockExclusive(&(vp->srw_lock));
	else			AcquireSRWLockShared(&(vp->srw_lock));
}
// Unlock access to a variable (exclusive or shared)
__forceinline void	VARMAN_UNLOCK_VARIABLE(_VarRecord *vp, Bool32 exclusive)
{
	if (exclusive)	ReleaseSRWLockExclusive(&(vp->srw_lock));
	else			ReleaseSRWLockShared(&(vp->srw_lock));
}
// Lock access to two variables (exclusive or/and shared)
// Handles situations when any variable pointer is NULL or pointers are identical
// (*) variables are locked in the order of their addresses in memory
__forceinline void	VARMAN_LOCK_2VARIABLES(_VarRecord *vp1, Bool32 exclusive1, _VarRecord *vp2, Bool32 exclusive2)
{
	if (!vp1 && !vp2)	return;
	if (vp1 && !vp2)	{ VARMAN_LOCK_VARIABLE(vp1, exclusive1);	return; }
	if (!vp1 && vp2)	{ VARMAN_LOCK_VARIABLE(vp2, exclusive2);	return; }
	if (vp1 == vp2)		{
		VARMAN_LOCK_VARIABLE(vp1, exclusive1 || exclusive2);
	}
	else if ((size_t)vp1 < (size_t)vp2) {
		VARMAN_LOCK_VARIABLE(vp1, exclusive1);
		VARMAN_LOCK_VARIABLE(vp2, exclusive2);
	}
	else {
		VARMAN_LOCK_VARIABLE(vp2, exclusive2);
		VARMAN_LOCK_VARIABLE(vp1, exclusive1);
	}
}
// Unlock access to two variables (exclusive or/and shared)
// Handles situations when any variable pointer is NULL or pointers are identical
// (*) variables are unlocked in the reverse order of their addresses in memory
__forceinline void	VARMAN_UNLOCK_2VARIABLES(_VarRecord *vp1, Bool32 exclusive1, _VarRecord *vp2, Bool32 exclusive2)
{
	if (!vp1 && !vp2)	return;
	if (vp1 && !vp2)	{ VARMAN_UNLOCK_VARIABLE(vp1, exclusive1);	return; }
	if (!vp1 && vp2)	{ VARMAN_UNLOCK_VARIABLE(vp2, exclusive2);	return; }
	if (vp1 == vp2) {
		VARMAN_UNLOCK_VARIABLE(vp1, exclusive1 || exclusive2);
	}
	else if ((size_t)vp1 > (size_t)vp2) {
		VARMAN_UNLOCK_VARIABLE(vp1, exclusive1);
		VARMAN_UNLOCK_VARIABLE(vp2, exclusive2);
	}
	else {
		VARMAN_UNLOCK_VARIABLE(vp2, exclusive2);
		VARMAN_UNLOCK_VARIABLE(vp1, exclusive1);
	}
}
#pragma warning (pop)
// <<< #CE_4.0.4 2026-12-10


#endif
