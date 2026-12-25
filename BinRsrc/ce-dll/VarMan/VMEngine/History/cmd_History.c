/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */

// =================================
// "Create History" command executor
// =================================
MgErr vmCmd_History_Create(	int32			vch,
							LStrHandle		name,
							_VHistParams	*histPars,
							Bool32			enaWriterIDs,
							LVBoolean		*err_f,
							uInt16			*err_c)
{
	_VarRecord	*vp;
	LVBoolean	glob;
	MgErr		err = noErr;

	if (*err_f) {
		*err_c = VM_ERR_INPUTERROR;
		return noErr;
	}
	*err_c = VM_ERR_NOERROR;

	// ### find the variable
	glob = (vch == -1) ? LVTRUE : LVFALSE;
	if ( !(vp = __GetVarPointer(vch, &glob, name, NULL, err_c))) {
		*err_f	= LVTRUE;
		return noErr;		// err_c is already set
	}
	VARMAN_LOCK_VARIABLE(vp, TRUE);			// >>> #CE_4.0.4 2026-12-11
	err = _VHistory_Create(vp, histPars, enaWriterIDs, err_f, err_c);
	VARMAN_UNLOCK_VARIABLE(vp, TRUE);		// >>> #CE_4.0.4 2026-12-11
	return	err;
}

// ==================================
// "Destroy History" command executor
// ==================================
MgErr vmCmd_History_Destroy(	int32		vch,
								LStrHandle	name,
								LVBoolean	*err_f,
								uInt16		*err_c)
{
	_VarRecord	*vp;
	LVBoolean	glob;
	MgErr		err = noErr;

	if (*err_f) {
		*err_c = VM_ERR_INPUTERROR;
		return noErr;
	}
	*err_c = VM_ERR_NOERROR;

	// ### find the variable
	glob = (vch == -1) ? LVTRUE : LVFALSE;
	if ( !(vp = __GetVarPointer(vch, &glob, name, NULL, err_c))) {
		*err_f	= LVTRUE;
		return noErr;			// err_c is already set
	}
	VARMAN_LOCK_VARIABLE(vp, TRUE);		// >>> #CE_4.0.4 2026-12-11
	if (!(vp->hist)) {
		*err_f = LVTRUE;
		*err_c = VM_ERR_HIST_NOHISTORY;
	}
	else {
		err = _VHistory_Destroy(vp);
	}
	VARMAN_UNLOCK_VARIABLE(vp, TRUE);		// >>> #CE_4.0.4 2026-12-11
	return	err;
}


// ========================================
// "Access History" command executor
// ========================================
MgErr vmCmd_History_Access(	int32			vch,
							LStrHandle		name,
							LVBoolean		*hasWrID_out,	// >>> #CE_3.1.0 2026-08-23
							VHistAcc_func	extFunc,
							void			*extData,
							LVBoolean		*err_f,
							uInt16			*err_c	)
{
	_VarRecord	*vp;
	LVBoolean	glob;
	MgErr		err = noErr;

	if (*err_f) {
		*err_c = VM_ERR_INPUTERROR;
		return noErr;
	}
	*err_c = VM_ERR_NOERROR;

	// ### find the variable
	glob = (vch == -1) ? LVTRUE : LVFALSE;
	if ( !(vp = __GetVarPointer(vch, &glob, name, NULL, err_c))) {
		*err_f	= LVTRUE;
		return noErr;			// err_c is already set
	}
	VARMAN_LOCK_VARIABLE(vp, FALSE);		// >>> #CE_4.0.4 2026-12-11

	if (!(vp->hist)) {
		*err_f = LVTRUE;
		*err_c = VM_ERR_HIST_NOHISTORY;
	}
	else {
		if (hasWrID_out) {
			*hasWrID_out = (vp->hist->writerIDs != NULL ? LVTRUE : LVFALSE);		// >>> #CE_3.1.0 2026-08-23
		}
		err = extFunc(vp->hist, extData, err_f, err_c);
	}
	VARMAN_UNLOCK_VARIABLE(vp, FALSE);		// >>> #CE_4.0.4 2026-12-11
	return	err;
}


// ================================
// "Reset History" command executor
// ================================
MgErr vmCmd_History_Reset(	int32		vch,
							LStrHandle	name,
							LVBoolean	*err_f,
							uInt16		*err_c)
{
	_VarRecord	*vp;
	LVBoolean	glob;
	MgErr		err = noErr;

	if (*err_f) {
		*err_c = VM_ERR_INPUTERROR;
		return noErr;
	}
	*err_c = VM_ERR_NOERROR;

	// ### find the variable
	glob = (vch == -1) ? LVTRUE : LVFALSE;
	if ( !(vp = __GetVarPointer(vch, &glob, name, NULL, err_c))) {
		*err_f	= LVTRUE;
		return noErr;			// err_c is already set
	}
	VARMAN_LOCK_VARIABLE(vp, TRUE);		// >>> #CE_4.0.4 2026-12-11
	if (!(vp->hist)) {
		*err_f = LVTRUE;
		*err_c = VM_ERR_HIST_NOHISTORY;
	}
	else {
		err = _VHistory_Reset(vp);
	}
	VARMAN_UNLOCK_VARIABLE(vp, TRUE);		// >>> #CE_4.0.4 2026-12-11
	return	err;
}

// ====================================
// "Configure History" command executor
// ====================================
MgErr vmCmd_History_Config(	int32			vch,
							LStrHandle		name,
							_VHistParams	*hpars,
							LVBoolean		*err_f,
							uInt16			*err_c)
{
	_VarRecord	*vp;
	LVBoolean	glob;
	MgErr		err = noErr;

	if (*err_f) {
		*err_c = VM_ERR_INPUTERROR;
		return noErr;
	}
	*err_c = VM_ERR_NOERROR;

	// ### find the the variable
	glob = (vch == -1) ? LVTRUE : LVFALSE;
	if ( !(vp = __GetVarPointer(vch, &glob, name, NULL, err_c))) {
		*err_f	= LVTRUE;
		return noErr;			// err_c is aready set
	}
	VARMAN_LOCK_VARIABLE(vp, TRUE);		// >>> #CE_4.0.4 2026-12-11
	if (!(vp->hist)) {
		*err_f = LVTRUE;
		*err_c = VM_ERR_HIST_NOHISTORY;
	}
	else {
		err = _VHistory_Config(vp, hpars);
	}
	VARMAN_UNLOCK_VARIABLE(vp, TRUE);		// >>> #CE_4.0.4 2026-12-11
	return	err;
}
