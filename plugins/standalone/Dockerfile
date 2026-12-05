ARG BASE_IMAGE=ubuntu@sha256:6a06111c3b0a8600feadb270aec771dc239bf407b25625f93f44ab00e11f4d3c
FROM ${BASE_IMAGE}

RUN apt-get update \
 && apt-get install -y --no-install-recommends \
      build-essential cargo cmake fonts-dejavu-core imagemagick tesseract-ocr \
      tesseract-ocr-eng xauth xdotool xvfb \
 && rm -rf /var/lib/apt/lists/*
