/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */


// ========================================================
// Extended function for reading variable values
// ========================================================
// >>> #CE_3.0 2025-04-22
// if 'par->str' is NULL, string data are not copied
// <<< #CE_3.0 2025-04-22
MgErr	vmCmd_Var_GetValueEx(
				int32				vch,
				LVBoolean			*glob,
				LStrHandle			name,
				_VarInfo			*par,
				_VM_VI_WriteStats	*wrStats,		// >>> #CE_3.1.0-r6 2026-09-18
				_VM_EXT_FUNC		*extfunc,	//extension function
				void				*extdata,	//extension data
				LVBoolean			*err_f,
				uInt16				*err_c )
{
	_VarRecord *vp;
	 MgErr 		err = noErr;

	if (*err_f) {
		*err_c = VM_ERR_INPUTERROR;
		return noErr;
	}
	*err_c = VM_ERR_NOERROR;


	// *** find the variable
	if ( vp = __GetVarPointer(vch, glob, name, NULL, err_c) ) {
		VARMAN_LOCK_VARIABLE(vp, FALSE);		// >>> #CE_4.0.4 2026-12-11
		if (extfunc)	err = extfunc(name, &(vp->inf), par, extdata, err_f, err_c);
		else			err = Var_Copy( par, &(vp->inf));
		if (wrStats)
			__ReadVarWritingStats(vp, wrStats);
		VARMAN_UNLOCK_VARIABLE(vp, FALSE);		// >>> #CE_4.0.4 2026-12-11
	}
	else {
		*err_f	= LVTRUE;
	}
	return err;
}

// ========================================================
// Simplified function for reading variable values
// ========================================================
// >>> #CE_3.0 2025-04-22
// if 'par->str' is NULL, string data are not copied
// <<< #CE_3.0 2025-04-22
MgErr	vmCmd_Var_GetValue(
				int32				vch,
				LVBoolean			*glob,
				LStrHandle			name,
				_VarInfo			*par,
				_VM_VI_WriteStats	*wrStats,		// >>> #CE_3.1.0-r6 2026-09-18
				LVBoolean			*err_f,
				uInt16				*err_c )
{
	_VarRecord *vp;
	MgErr 		err = noErr;

	if (*err_f) {
		*err_c = VM_ERR_INPUTERROR;
		return noErr;
	}
	*err_c = VM_ERR_NOERROR;

	// *** find the variable and copy its value
	if (vp = __GetVarPointer(vch, glob, name, NULL, err_c)) {
		VARMAN_LOCK_VARIABLE(vp, FALSE);		// >>> #CE_4.0.4 2026-12-11
		err = Var_Copy( par, &(vp->inf));
		if (wrStats)
			__ReadVarWritingStats(vp, wrStats);
		VARMAN_UNLOCK_VARIABLE(vp, FALSE);		// >>> #CE_4.0.4 2026-12-11
	}
	else {
		 *err_f	= LVTRUE;
	}
	return err;
}
