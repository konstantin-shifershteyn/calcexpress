/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */


MgErr	__Create_RandomName(uChar **str);

// =====================================================

MgErr	__varCreate_CmdX (
				int32				vch,
				LVBoolean			*glob,
				LStrHandle			name,
				_VarInfo			*par,
				uInt32				writerID,		// >>> #CE_3.0.7 2026-07-23
				_VM_VI_WriteStats	*wrStats,		// >>> #CE_3.1.0-r6 2026-09-18
				_VM_EXT_FUNC		*extfunc,		//extension function
				void				*extdata,		//extension data
				_VarInfo			**vipp,			//a pointer to buffer to save a pointer to _VarInfo
				LVBoolean			*err_f,
				uInt16				*err_c )
{
	uChar			*RndName = NULL;	// !!!
	_NameAliasInfo	nai;
	_VarRecord		*vp;
	int32			idx;
	_HashTableRec	*hktbl;
	MgErr			err = noErr;

	if (*err_f) {
		*err_c = VM_ERR_INPUTERROR;
		return noErr;
	}
	*err_c = VM_ERR_NOERROR;

	// ### get the Variable Context index
	if (*glob)	idx = CTBL_GBLIDX;
	else		idx = ctbl_find_index(vch);
	if (idx < 0) {
		*err_f = LVTRUE;
		*err_c = VM_ERR_CTX_INVHANDLE;
		goto out;
	}
	// ### pointer to the Hash Table
	hktbl = &(((*vm_ctblHdl)->data[idx]).hktbl[0]);	//	hktbl = ((*ctbl)->data[idx]).hktbl;

	// ### parse name_spec
	if ( _ParseNameAlias(name, &nai, TRUE, err_c))	{	// >>> #CE_3.0.2 2026-06-14
		*err_f = LVTRUE;
		goto out;	// err_f и err_c уже установлены
	}
	// ### if no name, create a unique random name
	if (!nai.flgName) {
		if (err = __Create_RandomName(&RndName))
			goto out;
		nai.pntName = RndName;
		nai.lenName = StrLen(RndName);
	}
	// ### create the variable and add it to the Hash Table
	err = Var_Create( hktbl, nai.pntName, nai.lenName, par, writerID, extfunc, extdata, &vp, err_f, err_c);
	if (err || *err_f)
		goto out;
	//vp->vchandle = vch;	// >>> #CE_4.0.4 2026-12-15
	vp->vchandle = ((*vm_ctblHdl)->data[idx]).key;	// >>> #CE_4.0.4 2026-12-15

	// ### write pointer to _VarInfo
	if (vipp) {
		*vipp = &(vp->inf);
	}
	// ### create an alias if requested
	if (nai.flgAlias) {
		err = Alias_Create( nai.pntAlias, nai.lenAlias, vp, idx, err_f, err_c);
		if (err || *err_f) {
			// *** If alias is not created, destroy the variable
			Var_Delete(hktbl, vp->name, TRUE);	// >>> #CE_4.0.4 2026-12-15
			goto out;
		}
	}

	if (wrStats)
		__ReadVarWritingStats(vp, wrStats);

out:
	if (RndName)
		DSDisposePtr(RndName);

	return err;
}

// ====================================================
MgErr	vmCmd_Var_CreateEx(
				int32				vch,
				LVBoolean			*glob,
				LStrHandle			name,
				_VarInfo			*par,
				uInt32				writerID,		// >>> #CE_3.0.7 2026-07-23
				_VM_VI_WriteStats	*wrStats,		// >>> #CE_3.1.0-r6 2026-09-18
				_VM_EXT_FUNC		*extfunc,		//extension function
				void				*extdata,		//extension data
				LVBoolean			*err_f,
				uInt16				*err_c)
{
	MgErr	err;

	VARMAN_LOCK_EXCLUSIVE();

	err = __varCreate_CmdX(vch, glob, name, par, writerID, wrStats, extfunc, extdata, NULL, err_f, err_c);

	VARMAN_UNLOCK_EXCLUSIVE();

	return err;
}

// ====================================================
MgErr	vmCmd_Var_Create(
				int32				vch,
				LVBoolean			*glob,
				LStrHandle			name,
				_VarInfo			*par,
				uInt32				writerID,		// >>> #CE_3.0.7 2026-07-23
				_VM_VI_WriteStats	*wrStats,		// >>> #CE_3.1.0-r6 2026-09-18
				LVBoolean			*err_f,
				uInt16				*err_c)
{
	MgErr	err;

	VARMAN_LOCK_EXCLUSIVE();

	err = __varCreate_CmdX(vch, glob, name, par, writerID, wrStats, NULL, NULL, NULL, err_f, err_c);

	// ### Destroy pending deleted variables (conditionally)
	//varman_DelVarList_Clear(FALSE);			// >>> #CE_4.0.4 2026-12-15

	VARMAN_UNLOCK_EXCLUSIVE();

	return err;
}
