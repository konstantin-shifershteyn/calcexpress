/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */

#pragma once

#include <extcode.h>

#include <VMEngine.h>
#include <VMEngine_Constants.h>


extern	_CTable	*vm_ctblPnt;

// =============================================
// Checks if the element of the Context Table with the given index is free
// =============================================
__forceinline  Bool32 ctbl_is_el_free(int32 idx)
{
	return (vm_ctblPnt->data[idx].key == -1);		// >>> #CE_3.0.2 2026-06-18
}
// =============================================
// Returns the index of the given Variable Context in the Context Table.
// If VC Handle is invalid, returns -1
// =============================================
__forceinline int32 ctbl_find_index(int32 vch)
{
	int32	index;
	if (vch > 0) {
		index = CTBL_INDEX(vch);
		if (index < vm_ctblPnt->dimSize)
			if (vm_ctblPnt->data[index].key == vch)
				return index;
	}
	return -1;
}
// =============================================
// Returns the index of the given Variable Context in the Context Table.
// If VC Handle is invalid, returns the index of the Global Context if allowed;
// otherwise, returns -1.
// =============================================
__forceinline int32	__fastcall Get_Context_Index( int32 vch, Bool32 enaGlobal, uInt16 *err_c)
{
	int32	idx;
	if ( (idx = ctbl_find_index(vch)) < 0) {
		if (enaGlobal) {
			idx = CTBL_GBLIDX;
		}
		else {
			*err_c = VM_ERR_CTX_INVHANDLE;
			return -1;	//__ER__;
		}
	}
	return idx;
}
// =============================================
// Returns either the index of the Global Context or the index of the given Variable Context.
// If VC Handle is invalid, returns -1.
// =============================================
__inline int32	Get_Context_Index_SG( int32 vch, LVBoolean global, uInt16 *err_c)
{
	int32	idx;
	if (global)
		return	CTBL_GBLIDX;
	if ((idx = ctbl_find_index(vch)) < 0) {
		*err_c = VM_ERR_CTX_INVHANDLE;
		return -1;	//__ER__;
	}
	return idx;
}

// ###########################################################

__forceinline	size_t __fastcall	__VC_GetOwner(int32 vch)
{
	int32 idx = ctbl_find_index(vch);
	return idx >= 0 ? vm_ctblPnt->data[idx].ownerID : 0;
}
// ---------------------
__forceinline	void	__fastcall	__VC_SetOwner(int32 vch, size_t ownerID)
{
	int32 idx = ctbl_find_index(vch);
	if (idx >= 0)
		vm_ctblPnt->data[idx].ownerID = ownerID;
}
// ---------------------
__forceinline	Bool32 __fastcall	__VC_IsOwned(int32 vch)
{
	int32 idx = ctbl_find_index(vch);
	return ((idx >= 0) && (vm_ctblPnt->data[idx].ownerID != 0));
}
// ---------------------
__forceinline	Bool32 __fastcall	__VC_IsValid(int32 vch)
{
	return (ctbl_find_index(vch) >= 0);
}
// ---------------------
__forceinline	Bool32 __fastcall	__VC_ErrorIfOwned(int32 vch, uInt16 *err_c, LVBoolean *err_f)
{
	int32 idx = ctbl_find_index(vch);
	if ((idx >= 0) && (vm_ctblPnt->data[idx].ownerID != 0)) {
		if (err_c)	*err_c = VM_ERR_CTX_BUSY;
		if (err_f)	*err_f = LVTRUE;
		return TRUE;
	}
	return FALSE;
}


// ###########################################################

int32	ctbl_new_handle(int32 index);
MgErr	ctbl_fill_el(int32 idx, int32 vch, LStrHandle Creator, int32 lifetime);
MgErr	__fastcall ctbl_free_el(int32 idx, Bool32 destroyVars);
int32	ctbl_create(void);
MgErr	ContextTable_Destroy(void);
MgErr	ContextTable_Init(void);
int32	__fastcall ctbl_find_free(void);

Bool32	vcName_test_syntax(LStrHandle name);
int32	vcName_find_name(LStrHandle name);
void	vcName_reset_names(void);
