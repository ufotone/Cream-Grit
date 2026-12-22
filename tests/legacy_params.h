#pragma once
#include <algorithm>
#include <cstddef>

// Adapter for frozen pre-split DSP/VST references. Historical spatial slots
// exist only in the test references, not in the MASTER parameter state.
inline void copyToLegacy(const int* current,int* old,std::size_t count){
  std::fill(old,old+count,0);
#ifdef CREAM_GRIT_MASTER
  std::copy(current,current+16,old);
  old[16]=0;old[17]=8;old[18]=50;
  old[19]=0;old[20]=18;old[21]=60;
  old[22]=current[cream::kPanRate];old[23]=current[cream::kPanWave];
  for(std::size_t i=0;i<2&&24+i<count;++i)old[24+i]=current[cream::kComp+i];
#else
  std::copy(current,current+std::min(count,std::size_t(cream::kCount)),old);
#endif
}
