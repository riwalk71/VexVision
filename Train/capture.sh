#!/usr/bin/env bash

MAGIC_STRING="__END__"

if [[ $# -ne 1 ]]; then
    echo "Usage: $0 <dataset>"
    exit 1
fi

DATASET="$1"

RAW_RUN_DIR="rawdata/${DATASET}"
STAGING_FILE="rawdata/staging.csv"
TRAINING_CSV="rawdata/${DATASET}/training.csv"
VALIDATION_CSV="rawdata/${DATASET}/validation.csv"

HORIZONTAL_METRICS="models/${DATASET}/horizontal_metrics.json"
PROXIMITY_METRICS="models/${DATASET}/proximity_metrics.json"

mkdir -p "$RAW_RUN_DIR"
rm $STAGING_FILE

next_run_number() {
    last=$(ls "$RAW_RUN_DIR" | sed 's/.csv//g' | awk -F '_' '{ print $NF }' | sort -r | head -n 1)
    echo $(($last + 1))
}

rebuild_training_data() {
    cat "$RAW_RUN_DIR"/run_*.csv | head -n 1 > "$TRAINING_CSV"
    cat "$RAW_RUN_DIR"/run_*.csv | grep -v "sample_index" >> "$TRAINING_CSV"
}

run_training() {

    echo ""
    echo "========================================"
    echo "  Running Training Pipeline"
    echo "========================================"

    rebuild_training_data

    local run_num
    run_num="$(next_run_number)"
    
    local run_file
    run_file="$(printf "%s/run_%02d.csv" "$RAW_RUN_DIR" "$run_num")"

    rm $VALIDATION_CSV
    mv $STAGING_FILE $run_file
    cp $run_file $VALIDATION_CSV

    make DATASET="$DATASET" all

    echo "----------------------------------------"
    echo "  Training Complete"
    echo ""
    echo "Horizontal Results:"
    cat $HORIZONTAL_METRICS | grep "train_accuracy"
    cat $HORIZONTAL_METRICS | grep "val_accuracy"
    echo "Proximity Results:"
    cat $PROXIMITY_METRICS | grep "train_accuracy"
    cat $PROXIMITY_METRICS | grep "val_accuracy"

    echo ""
    echo "Listening ..."
}

echo "Listening ..."

while IFS= read -r line; do

    # Remove any trailing carriage returns (very common on serial)
    line="${line%$'\r'}"
    
    if [[ "$line" == "$MAGIC_STRING" ]]; then

        if [ $(ls "$RAW_RUN_DIR" | grep run_ | wc -l) -eq 0 ]; then
            seed_file="$(printf "%s/run_00.csv" "$RAW_RUN_DIR" )"
            mv $STAGING_FILE $seed_file
            echo "Created Initial Seed File!"
            echo "Listening ..."
        else
            run_training
        fi
    else
        printf '%s\n' "$line"
        printf '%s\n' "$line" >> "$STAGING_FILE"
    fi
done
