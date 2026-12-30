const cases = [
  {name:'Label flips', file:'label-flips', note:'Six rows differ. IDs 6 and 7 change from pass to fail.', after:studentFiles.after},
  {name:'Study-time correction', file:'study-time', note:'Student 5 still fails, but their recorded study time changes from 180 to 210 minutes.',after:studentFiles.before.map(r=>r.id==='5'?{...r,study_minutes:'210'}:r)},
  {name:'Cluster correction', file:'cluster-only', note:'Student 6 moves from transition to extended. The classifier uses study minutes, so this edit preserves its predictions.',after:studentFiles.before.map(r=>r.id==='6'?{...r,cluster:'extended'}:r)}
];
