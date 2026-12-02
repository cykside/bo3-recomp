#!/bin/bash
# encode.sh <name> <start s> <length s> [webp fps] [webp quality]: raw/<name>.mp4 -> <name>.mp4 (H.264, 1920x1080, 60 fps, no audio)
# and <name>.webp (animated, 1280 wide, whole frames: webp_full.py says why), then the WebP checked (check_clip.py) against the MP4,
# for information, and against the very frames it was made from: that check's status is the script's.
# Environment: FFMPEG (ffmpeg), CLIPS (the folder with raw/, default .), SRC (the raw's name when not <name>), WEBP_ONLY=1 (keep the MP4),
# WEBP_MB (4.5: the WebP's size limit, the quality is lowered to keep it), VF (filters before the scaling, e.g. a fade), TARGET_MB, CRF, W, H.
set -e
T=$(cd "$(dirname "$0")" && pwd)
F=${FFMPEG:-ffmpeg}
PY=${PYTHON:-python}
cd "${CLIPS:-.}"
n=$1; ss=$2; t=$3; wf=${4:-12}; wq=${5:-40}
pre=${VF:+$VF,}
if [ -z "$WEBP_ONLY" ]; then
  MR=${MAXRATE:-$(awk "BEGIN{printf \"%d\", ${TARGET_MB:-7.3}*8000/$t}")k}
  "$F" -v error -y -ss $ss -t $t -i raw/${SRC:-$n}.mp4 -an -vf "${pre}fps=60,scale=${W:-1920}:${H:-1080}:flags=lanczos,format=yuv420p" -c:v libx264 -preset slow -crf ${CRF:-23} -maxrate $MR -bufsize $(awk "BEGIN{printf \"%d\", ${MR%k}*2}")k -profile:v high -movflags +faststart $n.mp4 </dev/null
fi
"$F" -v error -ss $ss -t $t -i raw/${SRC:-$n}.mp4 -an -vf "${pre}fps=$wf,scale=1280:720:flags=lanczos" -f rawvideo -pix_fmt rgb24 - </dev/null \
  | "$PY" "$T/webp_full.py" $n.webp 1280 720 $wf $wq ${WEBP_MB:-4.5}
ls -l $n.mp4 $n.webp </dev/null
"$PY" "$T/check_clip.py" $n.webp $n.mp4 --ffmpeg "$F" || true
"$PY" "$T/check_clip.py" $n.webp raw/${SRC:-$n}.mp4 --source $ss $t $wf --vf "$VF" --ffmpeg "$F"
