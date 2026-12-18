# ---- Stage 1: build and test ----
# Start from an image that already has the gcc C compiler.
FROM gcc:14.2 AS build

# Work inside the folder /app.
WORKDIR /app

# Copy the program and its unit tests into the image.
COPY examprep.c test_examprep.c ./

# Run the unit tests. If one fails, the build stops here.
RUN gcc -o test_examprep test_examprep.c && ./test_examprep

# Compile the real program. -static puts everything it needs inside the file,
# so it can run in the empty image below.
RUN gcc -static -o examprep examprep.c

# ---- Stage 2: the small final image ----
# scratch is a completely empty image, so the final image is tiny.
FROM scratch

# A version number you can change with: docker build --build-arg VERSION=1.1
ARG VERSION=1.0
LABEL version="${VERSION}"
LABEL description="Exam prep planner"

# Copy only the finished program from stage 1.
COPY --from=build /app/examprep /examprep

# Run as a normal user (65534 = nobody), not as root, for safety.
USER 65534:65534

# When the container starts, run the program.
# Anything after the image name in docker run is passed to it,
# e.g. docker run --rm examprep:1.0 7.5 14 11 4 30 2
ENTRYPOINT ["/examprep"]
