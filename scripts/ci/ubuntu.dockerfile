FROM ubuntu:noble
COPY --from=gcr.io/kaniko-project/executor:debug \
	/kaniko/ssl/certs/ca-certificates.crt \
	/etc/ssl/certs/ca-certificates.crt
RUN sed -i 's|http://|https://|g' /etc/apt/sources.list.d/ubuntu.sources && \
	dpkg --add-architecture i386 && \
	apt-get -o Acquire::ForceIPv4=true -o Acquire::Retries=3 \
		-o APT::Update::Error-Mode=any update && \
	apt-get -o Acquire::ForceIPv4=true -o Acquire::Retries=3 \
		install -y --no-install-recommends \
		ca-certificates \
		g++ \
		g++-multilib \
		cmake \
		make \
		automake \
		autoconf \
		libtool \		python3 \
		libgl-dev \
		libvulkan-dev \
		libgl-dev:i386 \
		libvulkan-dev:i386 && \
	rm -r /var/lib/apt/lists/*
