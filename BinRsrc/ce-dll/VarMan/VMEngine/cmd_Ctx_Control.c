/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */


// =============================

MgErr	vmCmd_VarMan_Init( LVBoolean *err_f, uInt16 *err_c)
{
	MgErr	err = noErr;
	MgErr	_err = noErr;

	if (*err_f) {
		*err_c = VM_ERR_INPUTERROR;
		return noErr;
	}
	*err_c = VM_ERR_NOERROR;

	VARMAN_LOCK_EXCLUSIVE();

	// ### Create new global Context Table
	_err = ContextTable_Init();
	if (_err && !err) err = _err;

	// ### Destroy aliases (spare case)
	err = AliasHashTable_DestroyAll();
	if (_err && !err) err = _err;

	// ### Destroy pending deleted variables (conditionaly)
	err = varman_DelVarList_Clear(FALSE);	// >>> #CE_4.0.4 2026-12-15
	if (_err && !err) err = _err;

	VARMAN_UNLOCK_EXCLUSIVE();

	return err;
}

// =============================

MgErr	vmCmd_Context_Open(	
				int32		*vch,
				LStrHandle	Creator,
				int32		*lifetime,
				LVBoolean	*err_f,
				uInt16		*err_c)
{
	int32	idx;
	MgErr	err = noErr;

	*vch	= 0;	// !!!

	if (*err_f) {
		*err_c	= VM_ERR_INPUTERROR;
		return noErr;
	}
	*err_c = VM_ERR_NOERROR;

	VARMAN_LOCK_EXCLUSIVE();

	// ### Find a free element in the Context Table
	if ( (idx = ctbl_find_free()) < 0 )  {
		if ((idx = ctbl_create()) < 0) {	// extend the table if no free elements
			*err_f = LVTRUE;
			*err_c = VM_ERR_GENERIC_ERROR;
			if (idx != -1)
				err = mFullErr;
			goto out;
		}
	}
	// ### create the variable context
	*vch = ctbl_new_handle(idx);			// calc new VC Handle
	err = ctbl_fill_el(idx, *vch, Creator, *lifetime);	// fill in the context

	// ### Destroy pending deleted variables (conditionally)
	varman_DelVarList_Clear(FALSE);			// >>> #CE_4.0.4 2026-12-15
out:
	VARMAN_UNLOCK_EXCLUSIVE();
	
	return err;
}

// =============================

MgErr	vmCmd_Context_Close( int32 *vch, LVBoolean *err_f, uInt16 *err_c)
{
	int32	idx;
	MgErr	err = noErr;

	// ### close context regardless of an input error status
	// ### but preserve the value of *err_f
	if (*err_f)	*err_c = VM_ERR_INPUTERROR;
	else		*err_c = VM_ERR_NOERROR;

	VARMAN_LOCK_EXCLUSIVE();

	// ### Find the Variable Context
	if ( (idx = ctbl_find_index(*vch)) < 0) {	
		*err_f = LVTRUE;
		*err_c = VM_ERR_CTX_INVHANDLE;
	}
	else {
		err = ctbl_free_el(idx, FALSE);		// release memory
	}
	// ### Destroy pending deleted variables (conditionally)
	varman_DelVarList_Clear(FALSE);			// >>> #CE_4.0.4 2026-12-15

	VARMAN_UNLOCK_EXCLUSIVE();
	
	return err;
}

// =============================

MgErr	vmCmd_Context_Test( int32 *vch, LVBoolean *err_f, uInt16 *err_c)
{
	if (*err_f) {
		*err_c = VM_ERR_INPUTERROR;	return noErr;
	}
	*err_c = VM_ERR_NOERROR;

	VARMAN_LOCK_SHARED();

	if ( ctbl_find_index(*vch) < 0) {		// find
		*err_f = LVTRUE;					// not found
		*err_c = VM_ERR_CTX_INVHANDLE;
	}

	VARMAN_UNLOCK_SHARED();

	return noErr;
}

// =============================

MgErr	vmCmd_Context_GetInfo(	
				int32		*vch,
				LStrHandle	Creator,
				LStrHandle	vcName,
				int32		*lifetime,
				LVBoolean	*err_f,
				uInt16		*err_c)
{
	int32	idx;
	MgErr	err = noErr;

	*lifetime = 0;

	if (*err_f) {
		*err_c = VM_ERR_INPUTERROR;
		return noErr;
	}
	*err_c = VM_ERR_NOERROR;

	VARMAN_LOCK_SHARED();

	if (*vch == -1) {
		idx = CTBL_GBLIDX;				// Global Context
	}
	else {
		if ( (idx = ctbl_find_index(*vch)) < 0) {	// find
			*err_f = LVTRUE;				// not found
			*err_c = VM_ERR_CTX_INVHANDLE;
			goto out;
		}
	}
	// ### Context's life time value
	*lifetime = (*vm_ctblHdl)->data[idx].LifeTime;

	// ### Context's creator name
	if (err = LStr_Copy(Creator, (*vm_ctblHdl)->data[idx].Creator))
		goto out;

	// ### Context's name
	if (err = LStr_Copy(vcName , (*vm_ctblHdl)->data[idx].vcName))
		goto out;
out:
	if (err) {
		LStr_Clear(Creator);	// size = 0
		LStr_Clear(vcName);		// size = 0
	}
	VARMAN_UNLOCK_SHARED();

	return err;
}
