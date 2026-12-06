#pragma once
#include "gcn_gx_fifo.h"
#include "gcn_memory_3ds.h"
#include "gcn_pica_frames.h"

/* Experimental position-only bridge. The caller owns the frame, FIFO, RAM,
   renderer and this object; it must detach before releasing any of them. */
typedef struct MkddGxPicaBridge MkddGxPicaBridge;
MkddGxPicaBridge *mkdd_gx_pica_attach(MkddGxFifo *,mkdd_gcn_memory *,MkddPicaFrames *);
void mkdd_gx_pica_detach(MkddGxPicaBridge *);
void mkdd_gx_pica_mark_skipped_depth(MkddGxPicaBridge *,uint32_t destination);
void mkdd_gx_pica_note_course_capture(MkddGxPicaBridge *);
