module branch #(parameter int VALUE = 0);
    if (VALUE == 0) begin : enabled
        leaf_left specialized();
    end else begin : enabled
        leaf_right specialized();
    end
endmodule
