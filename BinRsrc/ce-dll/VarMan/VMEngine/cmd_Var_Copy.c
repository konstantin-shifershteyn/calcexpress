/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */


#define	VM_DST_ERR_OFFSET	1000	// influences CE variable functions + online help

// >>> #CE_4.0.4 2026-12-16 : REVAMPED
MgErr	vmCmd_Var_Copy(
				_VM_2Var_Info	*vars,
				uInt32			writerID,		// >>> #CE_3.0.7 2026-07-23
				LVBoolean		*err_f,
				uInt16			*err_c )
{
	_VarRecord	*svp = NULL, *dvp = NULL;
	_VarInfo	*src = NULL, *dst = NULL;
	LVBoolean	glob;
	MgErr		err = noErr;

	if (*err_f) {
		*err_c = VM_ERR_INPUTERROR;
		return noErr;
	}
	*err_c = VM_ERR_NOERROR;

	// ### find the source variable
	glob = (vars->src_vch == -1);
	if (!(svp = __GetVarPointer(vars->src_vch, &glob, vars->src_name, NULL, err_c))) {
		*err_f = LVTRUE;
		return err;			// err_c is already set
	}
	src = &(svp->inf);

	// ### find the destination variable
	glob = (vars->dst_vch == -1);
	if (!(dvp = __GetVarPointer(vars->dst_vch, &glob, vars->dst_name, NULL, err_c))) {
		*err_f = LVTRUE;
		goto create_dst;
	}
	dst = &(dvp->inf);

	// ### check for the same variable condition
	if (dvp == svp) {
		// *** if the same variable, just update var properties
		VARMAN_LOCK_VARIABLE(dvp, TRUE);	// lock the target variable
		dvp->writerID = writerID;
		__UpdateVarWritingTimeNow(dvp);
		if (dvp->hist)
			_VHistory_AddCurValue(dvp);
		VARMAN_UNLOCK_VARIABLE(dvp, TRUE);	// unlock the target variable
		return err;
	}
	// ### check the datatypes
	if (src->type != dst->type) {
		// *** error if different datatypes
		*err_c = VM_ERR_VAR_INVTYPE;
		*err_f = LVTRUE;
		return err;
	}
	// ### copy the source variable to the target variable
	VARMAN_LOCK_VARIABLE(svp, FALSE);		// lock the source variable (shared)
	VARMAN_LOCK_VARIABLE(dvp, TRUE);		// lock the target variable (exclusive)
	err = Var_Copy(dst, src);				// copy
	dvp->writerID = writerID;
	__UpdateVarWritingTimeNow(dvp);
	if (dvp->hist)
		_VHistory_AddCurValue(dvp);
	VARMAN_UNLOCK_VARIABLE(dvp, TRUE);		// unlock the target variable (exclusive)
	VARMAN_UNLOCK_VARIABLE(svp, FALSE);		// unlock the source variable (shared)
	return err;

	// ### The destination variable doesn't exist, create it if allowed
create_dst:
	if ((*err_c == VM_ERR_VAR_NOTFOUND) && vars->enaCreate) {
		// *** if the 'not found' error and it's allowed to create
		*err_f	= LVFALSE;
		*err_c	= 0;
		glob = (vars->dst_vch == -1);
		VARMAN_LOCK_EXCLUSIVE();				// lock VarMan to create the target variable
		VARMAN_LOCK_VARIABLE(svp, FALSE);		// lock the source variable (shared)
		// *** create the target variable and copy the source variable to it
		err = __varCreate_CmdX(vars->dst_vch,
			&glob,
			vars->dst_name,
			src,
			writerID, NULL,
			NULL, NULL,
			NULL,
			err_f, err_c);
		VARMAN_UNLOCK_VARIABLE(svp, FALSE);		// unlock the source variable (shared)
		VARMAN_UNLOCK_EXCLUSIVE();				// unlock VarMan
	}
	if (*err_f) {
		*err_c += VM_DST_ERR_OFFSET;
	}
	return err;
}
