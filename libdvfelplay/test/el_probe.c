/* SPDX-License-Identifier: GPL-2.0-or-later
 * Gazelle diagnostic only: decode EL to PRIVATE images and release them.
 * No kernel helper, frame injection, display register writes or composition.
 */
#include <android/log.h>
#include <android/hardware_buffer.h>
#include <media/NdkImageReader.h>
#include <media/NdkMediaCodec.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define LOG(...) __android_log_print(ANDROID_LOG_INFO,"dvfp_elprobe",__VA_ARGS__)
struct el_probe {
 AMediaCodec *codec; AImageReader *reader; pthread_t thread;
 atomic_int stop; atomic_uint queued, rendered, images, failed;
};
static void *drain(void *arg) {
 struct el_probe *p=arg;
 while (!atomic_load(&p->stop)) {
  AMediaCodecBufferInfo info;
  ssize_t idx=AMediaCodec_dequeueOutputBuffer(p->codec,&info,10000);
  if(idx==AMEDIACODEC_INFO_OUTPUT_FORMAT_CHANGED) {
   AMediaFormat *fmt=AMediaCodec_getOutputFormat(p->codec);
   LOG("EL output: %s",AMediaFormat_toString(fmt)); AMediaFormat_delete(fmt);
  }
  if(idx>=0) { AMediaCodec_releaseOutputBuffer(p->codec,idx,1); p->rendered++; }
  AImage *image=NULL;
  while(AImageReader_acquireNextImage(p->reader,&image)==AMEDIA_OK && image) {
   AHardwareBuffer *hb=NULL;
   if(AImage_getHardwareBuffer(image,&hb)==AMEDIA_OK && hb) {
    if(!p->images) { AHardwareBuffer_Desc desc; AHardwareBuffer_describe(hb,&desc);
     LOG("EL hardware buffer: %ux%u format=%u usage=%llu",desc.width,desc.height,desc.format,(unsigned long long)desc.usage); }
    p->images++;
   } else p->failed++;
   AImage_delete(image); image=NULL;
  }
 }
 return NULL;
}
void *el_probe_start(int w,int h) {
 struct el_probe *p=calloc(1,sizeof(*p)); if(!p)return NULL;
 ANativeWindow *window=NULL;
 if(AImageReader_newWithUsage(w/2,h/2,AIMAGE_FORMAT_PRIVATE,AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE | AHARDWAREBUFFER_USAGE_COMPOSER_OVERLAY,1,&p->reader)!=AMEDIA_OK ||
    AImageReader_getWindow(p->reader,&window)!=AMEDIA_OK) goto fail;
 p->codec=AMediaCodec_createCodecByName("OMX.amlogic.hevc.decoder.awesome");
 if(!p->codec)goto fail;
 AMediaFormat *fmt=AMediaFormat_new();
 AMediaFormat_setString(fmt,AMEDIAFORMAT_KEY_MIME,"video/hevc");
 AMediaFormat_setInt32(fmt,AMEDIAFORMAT_KEY_WIDTH,w/2);
 AMediaFormat_setInt32(fmt,AMEDIAFORMAT_KEY_HEIGHT,h/2);
 media_status_t r=AMediaCodec_configure(p->codec,fmt,window,NULL,0); AMediaFormat_delete(fmt);
 if(r!=AMEDIA_OK || AMediaCodec_start(p->codec)!=AMEDIA_OK)goto fail;
 if(pthread_create(&p->thread,NULL,drain,p)) {AMediaCodec_stop(p->codec);goto fail;}
 LOG("EL diagnostic decoder started alongside BL, no composition");return p;
fail:
 LOG("EL diagnostic decoder failed to start");
 if(p->codec)AMediaCodec_delete(p->codec);
 if(p->reader)AImageReader_delete(p->reader);
 free(p);return NULL;
}
static size_t sc(const unsigned char *d,size_t n,size_t pos) {
 for(size_t i=pos;i+3<=n;i++)if(!d[i]&&!d[i+1]&&d[i+2]==1)return i;
 return n;
}
void el_probe_queue(void *ctx,const unsigned char *data,size_t size,int64_t pts) {
 struct el_probe *p=ctx;if(!p)return;
 unsigned char *el=malloc(size);if(!el){p->failed++;return;}
 size_t len=0,start=sc(data,size,0);
 while(start<size) {
  size_t nal=start+3,next=sc(data,size,nal),end=next;
  while(end>nal&&!data[end-1])end--;
  if(end>nal+4 && ((data[nal]>>1)&63)==63) {
   memcpy(el+len,"\0\0\0\1",4);len+=4;
   memcpy(el+len,data+nal+2,end-nal-2);len+=end-nal-2;
  }
  start=next;
 }
 if(len) {
  ssize_t idx=AMediaCodec_dequeueInputBuffer(p->codec,100000);
  if(idx>=0) {
   size_t cap;unsigned char *buf=AMediaCodec_getInputBuffer(p->codec,idx,&cap);
   if(buf&&len<=cap) {memcpy(buf,el,len);if(AMediaCodec_queueInputBuffer(p->codec,idx,0,len,pts,0)==AMEDIA_OK)p->queued++;else p->failed++;}
   else {AMediaCodec_queueInputBuffer(p->codec,idx,0,0,pts,0);p->failed++;}
  }else p->failed++;
 }
 free(el);
}
void el_probe_stop(void *ctx) {
 struct el_probe *p=ctx;if(!p)return;
 atomic_store(&p->stop,1);pthread_join(p->thread,NULL);
 AMediaCodec_stop(p->codec);AMediaCodec_delete(p->codec);AImageReader_delete(p->reader);
 LOG("EL diagnostic done: queued=%u rendered=%u hardware_images=%u failed=%u",p->queued,p->rendered,p->images,p->failed);free(p);
}
