FROM apify/actor-python:3.12
# Build the zero-dependency C core into a shared library
USER root
RUN apt-get update && apt-get install -y --no-install-recommends gcc && rm -rf /var/lib/apt/lists/*
COPY c_core/ ./c_core/
RUN gcc -O3 -shared -fPIC -o libvajra_stream.so c_core/vajra_stream.c
COPY requirements.txt ./
RUN pip install --no-cache-dir -r requirements.txt
COPY . ./
CMD ["python", "-m", "src.main"]
